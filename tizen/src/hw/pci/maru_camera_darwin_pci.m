/*
 * Implementation of MARU Virtual Camera device by PCI bus on macOS.
 *
 * Copyright (c) 2011 - 2013 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 * JinHyung Jo <jinhyung.jo@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA  02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

#import <Cocoa/Cocoa.h>
#import <AVFoundation/AVFoundation.h>

#include "qemu-common.h"
#include "maru_camera_common.h"
#include "maru_camera_darwin.h"
#include "debug_ch.h"

MULTI_DEBUG_CHANNEL(tizen, maru-camera);

/* V4L2 defines copy from videodev2.h */
#define V4L2_CTRL_FLAG_SLIDER       0x0020

#define V4L2_CTRL_CLASS_USER        0x00980000
#define V4L2_CID_BASE               (V4L2_CTRL_CLASS_USER | 0x900)
#define V4L2_CID_BRIGHTNESS         (V4L2_CID_BASE + 0)
#define V4L2_CID_CONTRAST           (V4L2_CID_BASE + 1)
#define V4L2_CID_SATURATION         (V4L2_CID_BASE + 2)
#define V4L2_CID_SHARPNESS          (V4L2_CID_BASE + 27)

static uint32_t support_fmts[] = {
    V4L2_PIX_FMT_YUYV,
    V4L2_PIX_FMT_YUV420,
    V4L2_PIX_FMT_YVU420,
};

struct MCFrame {
    uint32_t width;
    uint32_t height;
};

static struct MCFrame support_frames[] = {
    { 640, 480 },
    { 352, 288 },
    { 320, 240 },
    { 176, 144 },
    { 160, 120 },
};

#define MARUCAM_CTRL_VALUE_MAX      20
#define MARUCAM_CTRL_VALUE_MIN      1
#define MARUCAM_CTRL_VALUE_MID      10
#define MARUCAM_CTRL_VALUE_STEP     1

enum {
    _MC_THREAD_PAUSED,
    _MC_THREAD_STREAMON,
    _MC_THREAD_STREAMOFF,
};

/***********************************
 * macOS camera helper functions
 ***********************************/

/* Convert Core Video format to FOURCC */
static uint32_t cv_to_fourcc(uint32_t cv_pix_fmt)
{
    switch (cv_pix_fmt) {
    case kCVPixelFormatType_420YpCbCr8Planar:
        return V4L2_PIX_FMT_YVU420;
    case kCVPixelFormatType_422YpCbCr8:
        return V4L2_PIX_FMT_UYVY;
    case kCVPixelFormatType_422YpCbCr8_yuvs:
        return V4L2_PIX_FMT_YUYV;
    case kCVPixelFormatType_32ARGB:
    case kCVPixelFormatType_32RGBA:
        return V4L2_PIX_FMT_RGB32;
    case kCVPixelFormatType_32BGRA:
    case kCVPixelFormatType_32ABGR:
        return V4L2_PIX_FMT_BGR32;
    case kCVPixelFormatType_24RGB:
        return V4L2_PIX_FMT_RGB24;
    case kCVPixelFormatType_24BGR:
        return V4L2_PIX_FMT_BGR32;
    default:
        ERR("Unknown pixel format '%.4s'", (const char *)&cv_pix_fmt);
        return 0;
    }
}

/******************************************************************
 **   Maru Camera Implementation
 *****************************************************************/
@interface MaruCameraDriver : NSObject <AVCaptureVideoDataOutputSampleBufferDelegate> {
    MaruCamState                    *mBase;

    AVCaptureDevice                 *mDevice;
    AVCaptureSession                *mSession;
    AVCaptureDeviceInput            *mInput;
    AVCaptureVideoDataOutput        *mOutput;

    dispatch_queue_t               mOutputQueue;

    uint32_t mFormat;
}

- (id)init:(MaruCamState *)setBase;
- (int)startCapture;
- (void)stopCapture;
- (int)setCaptureFormat:(int)width setHeight:(int)height setFormat:(uint32_t)format;
- (void)deviceWillClose;

@end

@implementation MaruCameraDriver

- (id)init:(MaruCamState *)setBase
{
    BOOL success = NO;
    NSError *error = nil;

    self = [super init];
    if (self) {
        /* Create the capture session */
        mSession = [[AVCaptureSession alloc] init];
    } else {
        ERR("Failed to initialize NSObject\n");
        return nil;
    }

    /* Find a video device */
    mDevice = [AVCaptureDevice defaultDeviceWithMediaType:AVMediaTypeVideo];
    if (!mDevice) {
        /* If a video input device can't be found or opened,
           try to find and open a muxed input device.         */
        mDevice = [AVCaptureDevice defaultDeviceWithMediaType:AVMediaTypeMuxed];
    }

    if (mDevice) {
        /* Add the video device to the session as a device input */
        mInput = [AVCaptureDeviceInput deviceInputWithDevice:mDevice error:&error];
        if (mInput == nil) {
            ERR("Failed to get AVCaptureDeviceInput instance\n");
            return nil;
        }
        success = [mSession canAddInput:mInput];
        if (success) {
            [mSession addInput:mInput];
        } else {
            ERR("Failed to add AVCaptureInput to the session\n");
            return nil;
        }

        mOutput = [[AVCaptureVideoDataOutput alloc] init];
        success = [mSession canAddOutput:mOutput];
        if (success) {
            [mSession addOutput:mOutput];
            mOutputQueue = dispatch_queue_create("VideoDataOutputQueue",
                                                 DISPATCH_QUEUE_SERIAL);

            [mOutput setSampleBufferDelegate:self queue:mOutputQueue];
        } else {
            ERR("Failed to add AVCaptureOutput to the session\n");
            return nil;
        }

        mBase = setBase;
        INFO("Camera session bundling successfully!\n");
        return self;
    } else {
        ERR("There is no available devices\n");
        return nil;
    }
}

- (int)startCapture
{
    if (![mSession isRunning]) {
        [mSession startRunning];
    } else {
        ERR("Capture session is already running, exit\n");
        return -1;
    }

    return 0;
}

- (void)stopCapture
{
    if ([mSession isRunning]) {
        [mSession stopRunning];
        while ([mSession isRunning]) {
            /* Wait Until Capture is stopped */
            [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.1]];
        }
    }
}

- (int)setCaptureFormat:(int)width setHeight:(int)height setFormat:(uint32_t)format
{
    int ret = -1;

    if (mSession == nil) {
        ERR("Capture session is not initiated.\n");
        return ret;
    }

    if (![mSession isRunning]) {
        /* Use default pixel format, UYVY */
        NSDictionary *settings = [NSDictionary dictionaryWithObjectsAndKeys:
                                    [NSNumber numberWithInt:kCVPixelFormatType_422YpCbCr8],
                                              kCVPixelBufferPixelFormatTypeKey,
                                    [NSNumber numberWithInt:width],
                                              kCVPixelBufferWidthKey,
                                    [NSNumber numberWithInt:height],
                                              kCVPixelBufferHeightKey,
                                    nil];
        [mOutput setVideoSettings:settings];
        mFormat = format;
        ret = 0;
    } else {
        ERR("Cannot set pixel buffer attributes when it's running.\n");
        return ret;
    }

    return ret;
}

- (void)deviceWillClose
{
    [mOutput setSampleBufferDelegate:nil queue:nil];
    dispatch_release(mOutputQueue);
}

/* Handle deallocation of memory for your capture objects */
- (void)dealloc
{
    [mSession release];
    [mInput release];
    [mOutput release];
    [mDevice release];

    [super dealloc];
}

- (void)captureOutput:(AVCaptureOutput *)captureOutput
         didOutputSampleBuffer:(CMSampleBufferRef)sampleBuffer
         fromConnection:(AVCaptureConnection *)connection
{
    /* Get a CMSampleBuffer's Core Video image buffer for the media data */
    CVImageBufferRef imageBuffer = CMSampleBufferGetImageBuffer(sampleBuffer);

    @synchronized (self) {
        // Lock the base address of the pixel buffer
        CVPixelBufferLockBaseAddress(imageBuffer, 0);

        const uint32_t src_fmt =
                cv_to_fourcc(CVPixelBufferGetPixelFormatType(imageBuffer));
        const uint32_t width = CVPixelBufferGetWidth(imageBuffer);
        const uint32_t height = CVPixelBufferGetHeight(imageBuffer);
        const size_t imgsize = CVPixelBufferGetBytesPerRow(imageBuffer) * height;
        const void *pixels = CVPixelBufferGetBaseAddress(imageBuffer);

        qemu_mutex_lock(&mBase->thread_mutex);
        if (mBase->streamon) {
            if (mBase->req_frame) {
                void *tmp_buf = mBase->vaddr +
                                mBase->buf_size *
                                (mBase->req_frame - 1);
                /* convert frame to v4l2 format */
                convert_frame(src_fmt, mFormat, width, height, imgsize,
                              (void *)pixels, tmp_buf, false);
                mBase->req_frame = 0; /* clear request */
                mBase->isr |= 0x01;   /* set a flag of rasing a interrupt */
                qemu_bh_schedule(mBase->tx_bh);
            }
        }
        qemu_mutex_unlock(&mBase->thread_mutex);

        CVPixelBufferUnlockBaseAddress(imageBuffer, 0);
    }
}

@end

/******************************************************************
 **   Maru Camera APIs
 *****************************************************************/

typedef struct MaruCameraDevice {
    /* Maru camera device object. */
    MaruCameraDriver *driver;

    uint32_t dst_width;
    uint32_t dst_height;
    uint32_t dst_fmt;
} MaruCameraDevice;

/* Golbal representation of the Maru camera */
MaruCameraDevice *mcd = NULL;

static uint32_t is_streamon(MaruCamState *state)
{
    uint32_t st;
    qemu_mutex_lock(&state->thread_mutex);
    st = state->streamon;
    qemu_mutex_unlock(&state->thread_mutex);
    return (st == _MC_THREAD_STREAMON);
}

static void set_stream_state(MaruCamState *state, uint32_t set_state)
{
    qemu_mutex_lock(&state->thread_mutex);
    state->streamon = set_state;
    qemu_mutex_unlock(&state->thread_mutex);
}

int marucam_device_check(int log_flag)
{
    return 1;
}

/**********************************************
 * MARU camera routines
 **********************************************/
void marucam_device_init(MaruCamState *state)
{
}

void marucam_device_exit(MaruCamState *state)
{
}

/* MARUCAM_CMD_OPEN */
void marucam_device_open(MaruCamState *state)
{
    MaruCamParam *param = state->param;
    param->top = 0;

    mcd = (MaruCameraDevice *)malloc(sizeof(MaruCameraDevice));
    if (mcd == NULL) {
        ERR("%s: MaruCameraDevice allocate failed\n", __func__);
        param->errCode = EINVAL;
        return;
    }
    memset(mcd, 0, sizeof(MaruCameraDevice));
    mcd->driver = [[MaruCameraDriver alloc] init:state];
    if (mcd->driver == nil) {
        ERR("Camera device open failed\n");
        [mcd->driver dealloc];
        free(mcd);
        param->errCode = EINVAL;
        return;
    }
    /* Set default values, TODO: can be smart? */
    mcd->dst_height = support_frames[0].height;
    mcd->dst_width = support_frames[0].width;
    mcd->dst_fmt = support_fmts[0];
    if ([mcd->driver setCaptureFormat:mcd->dst_width
                         setHeight:mcd->dst_height
                         setFormat:mcd->dst_fmt] < 0) {
        ERR("Set pixel format failed\n");
        param->errCode = EINVAL;
        return;
    }

    INFO("Camera opened!\n");
}

/* MARUCAM_CMD_CLOSE */
void marucam_device_close(MaruCamState *state)
{
    MaruCamParam *param = state->param;
    param->top = 0;

    if (mcd != NULL) {
        if (is_streamon(state)) {
            marucam_device_stop_preview(state);
        }
        [mcd->driver deviceWillClose];
        [mcd->driver dealloc];
        free(mcd);
        mcd = NULL;
    }

    INFO("Camera closed\n");
}

/* MARUCAM_CMD_START_PREVIEW */
void marucam_device_start_preview(MaruCamState *state)
{
    MaruCamParam *param = state->param;
    param->top = 0;

    state->buf_size = get_sizeimage(mcd->dst_fmt, mcd->dst_width, mcd->dst_height);

    INFO("Pixfmt(%c%c%c%c), W:H(%d:%d), buf size(%u)\n",
      (char)(mcd->dst_fmt), (char)(mcd->dst_fmt >> 8),
      (char)(mcd->dst_fmt >> 16), (char)(mcd->dst_fmt >> 24),
      mcd->dst_width, mcd->dst_height, state->buf_size);
    INFO("Starting preview\n");

    if (mcd->driver == nil) {
        ERR("%s: Start capture failed: invaild device", __func__);
        param->errCode = EINVAL;
        return;
    }

    [mcd->driver startCapture];

    set_stream_state(state, _MC_THREAD_STREAMON);
    INFO("Streaming on ......\n");
}

/* MARUCAM_CMD_STOP_PREVIEW */
void marucam_device_stop_preview(MaruCamState *state)
{
    MaruCamParam *param = state->param;
    param->top = 0;

    INFO("...... Streaming off\n");
    if (mcd->driver != nil) {
        [mcd->driver stopCapture];
    }
    state->buf_size = 0;

    set_stream_state(state, _MC_THREAD_STREAMOFF);
    INFO("Stopping preview\n");
}

/* MARUCAM_CMD_S_PARAM */
void marucam_device_s_param(MaruCamState *state)
{
    MaruCamParam *param = state->param;

    /* We use default FPS of the webcam */
    param->top = 0;
}

/* MARUCAM_CMD_G_PARAM */
void marucam_device_g_param(MaruCamState *state)
{
    MaruCamParam *param = state->param;
    /* We use default FPS of the webcam
     * return a fixed value on guest ini file (1/30).
     */
    param->top = 0;
    param->stack[0] = 0x1000; /* V4L2_CAP_TIMEPERFRAME */
    param->stack[1] = 1; /* numerator */
    param->stack[2] = 30; /* denominator */
}

/* MARUCAM_CMD_S_FMT */
void marucam_device_s_fmt(MaruCamState *state)
{
    MaruCamParam *param = state->param;
    uint32_t width, height, pixfmt, pidx, fidx;

    param->top = 0;
    width = param->stack[0];
    height = param->stack[1];
    pixfmt = param->stack[2];

    TRACE("Set format: width(%d), height(%d), pixfmt(%d, %.4s)\n",
         width, height, pixfmt, (const char*)&pixfmt);

    for (fidx = 0; fidx < ARRAY_SIZE(support_frames); fidx++) {
        if ((support_frames[fidx].width == width) &&
            (support_frames[fidx].height == height)) {
            break;
        }
    }
    if (fidx == ARRAY_SIZE(support_frames)) {
        param->errCode = EINVAL;
        return;
    }

    for (pidx = 0; pidx < ARRAY_SIZE(support_fmts); pidx++) {
        if (support_fmts[pidx] == pixfmt) {
            TRACE("pixfmt index is match: %d\n", pidx);
            break;
        }
    }
    if (pidx == ARRAY_SIZE(support_fmts)) {
        param->errCode = EINVAL;
        return;
    }

    if ((mcd->dst_width != width) ||
        (mcd->dst_height != height) ||
        (mcd->dst_fmt != pixfmt)) {
        if (mcd->driver == nil ||
            [mcd->driver setCaptureFormat:width
                         setHeight:height
                         setFormat:pixfmt] < 0) {
            ERR("Set pixel format failed\n");
            param->errCode = EINVAL;
            return;
        }

    }
    param->stack[0] = mcd->dst_width = support_frames[fidx].width;
    param->stack[1] = mcd->dst_height = support_frames[fidx].height;
    param->stack[2] = 1; /* V4L2_FIELD_NONE */
    param->stack[3] = mcd->dst_fmt = support_fmts[pidx];

    param->stack[4] = get_bytesperline(mcd->dst_fmt,
                                       mcd->dst_width);
    param->stack[5] = get_sizeimage(mcd->dst_fmt,
                                    mcd->dst_width,
                                    mcd->dst_height);
    param->stack[6] = 0;
    param->stack[7] = 0;

    TRACE("Set the format: w:h(%dx%d), fmt(0x%x), "
          "bytesperline(%d), sizeimage(%d), colorspace(%d)\n",
          param->stack[0], param->stack[1], param->stack[3], param->stack[4],
          param->stack[5], param->stack[6]);
}

/* MARUCAM_CMD_G_FMT */
void marucam_device_g_fmt(MaruCamState *state)
{
    MaruCamParam *param = state->param;

    param->top = 0;
    param->stack[0] = mcd->dst_width;
    param->stack[1] = mcd->dst_height;
    param->stack[2] = 1; /* V4L2_FIELD_NONE */
    param->stack[3] = mcd->dst_fmt;
    param->stack[4] = get_bytesperline(mcd->dst_fmt,
                                       mcd->dst_width);
    param->stack[5] = get_sizeimage(mcd->dst_fmt,
                                    mcd->dst_width,
                                    mcd->dst_height);
    param->stack[6] = 0;
    param->stack[7] = 0;

    TRACE("Get the format: w:h(%dx%d), fmt(0x%x), "
          "bytesperline(%d), sizeimage(%d), colorspace(%d)\n",
          param->stack[0], param->stack[1], param->stack[3], param->stack[4],
          param->stack[5], param->stack[6]);

}

void marucam_device_try_fmt(MaruCamState *state)
{
    TRACE("Try device frame format, use default setting ...\n");
}

/* Get specific pixelformat description */
void marucam_device_enum_fmt(MaruCamState *state)
{
    uint32_t index;
    MaruCamParam *param = state->param;

    param->top = 0;
    index = param->stack[0];

    if (index >= ARRAY_SIZE(support_fmts)) {
        param->errCode = EINVAL;
        return;
    }
    param->stack[1] = 0; /* flags = NONE */
    param->stack[2] = support_fmts[index]; /* pixelformat */
    switch (support_fmts[index]) {
    case V4L2_PIX_FMT_YUYV:
        memcpy(&param->stack[3], "YUYV", 32);
        break;
    case V4L2_PIX_FMT_UYVY:
        memcpy(&param->stack[3], "UYVY", 32);
        break;
    case V4L2_PIX_FMT_YUV420:
        memcpy(&param->stack[3], "YU12", 32);
        break;
    case V4L2_PIX_FMT_YVU420:
        memcpy(&param->stack[3], "YV12", 32);
        break;
    default:
        param->errCode = EINVAL;
        break;
    }
}

void marucam_device_qctrl(MaruCamState *state)
{
    uint32_t id, i;
    /* long property, min, max, step, def_val, set_val; */
    char name[32] = {0,};
    MaruCamParam *param = state->param;

    param->top = 0;
    id = param->stack[0];

    switch (id) {
    case V4L2_CID_BRIGHTNESS:
        TRACE("V4L2_CID_BRIGHTNESS\n");
        memcpy((void *)name, (void *)"brightness", 32);
        i = 0;
        break;
    case V4L2_CID_CONTRAST:
        TRACE("V4L2_CID_CONTRAST\n");
        memcpy((void *)name, (void *)"contrast", 32);
        i = 1;
        break;
    case V4L2_CID_SATURATION:
        TRACE("V4L2_CID_SATURATION\n");
        memcpy((void *)name, (void *)"saturation", 32);
        i = 2;
        break;
    case V4L2_CID_SHARPNESS:
        TRACE("V4L2_CID_SHARPNESS\n");
        memcpy((void *)name, (void *)"sharpness", 32);
        i = 3;
        break;
    default:
        param->errCode = EINVAL;
        return;
    }

    param->stack[0] = id;
    param->stack[1] = MARUCAM_CTRL_VALUE_MIN;  /* minimum */
    param->stack[2] = MARUCAM_CTRL_VALUE_MAX;  /* maximum */
    param->stack[3] = MARUCAM_CTRL_VALUE_STEP; /*  step   */
    param->stack[4] = MARUCAM_CTRL_VALUE_MID;  /* default_value */
    param->stack[5] = V4L2_CTRL_FLAG_SLIDER;
    /* name field setting */
    memcpy(&param->stack[6], (void *)name, sizeof(name)/sizeof(name[0]));
}

void marucam_device_s_ctrl(MaruCamState *state)
{
    INFO("[%s][Not Implemented] AVFoundation don't support setting "
         " brightness, contrast, saturation & sharpness\n", __func__);
}

void marucam_device_g_ctrl(MaruCamState *state)
{
    INFO("[%s][Not Implemented] AVFoundation don't support getting "
         " brightness, contrast, saturation & sharpness\n", __func__);
}

/* Get frame width & height */
void marucam_device_enum_fsizes(MaruCamState *state)
{
    uint32_t index, pixfmt, i;
    MaruCamParam *param = state->param;

    param->top = 0;
    index = param->stack[0];
    pixfmt = param->stack[1];

    if (index >= ARRAY_SIZE(support_frames)) {
        param->errCode = EINVAL;
        return;
    }
    for (i = 0; i < ARRAY_SIZE(support_fmts); i++) {
        if (support_fmts[i] == pixfmt) {
            break;
        }
    }

    if (i == ARRAY_SIZE(support_fmts)) {
        param->errCode = EINVAL;
        return;
    }

    param->stack[0] = support_frames[index].width;
    param->stack[1] = support_frames[index].height;
}

void marucam_device_enum_fintv(MaruCamState *state)
{
    MaruCamParam *param = state->param;
    param->top = 0;

    /* switch by index(param->stack[0]) */
    switch (param->stack[0]) {
    case 0:
        param->stack[1] = 30; /* denominator */
        break;
    default:
        param->errCode = EINVAL;
        return;
    }
    param->stack[0] = 1; /* numerator */
}
