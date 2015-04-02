/*
 * Implementation of MARU Virtual Camera device by PCI bus on MacOS.
 *
 * Copyright (c) 2011 - 2013 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 * Jun Tian <jun.j.tian@intel.com>
 * Jinhyung Jo <jinhyung.jo@samsung.com>
 * Sangho Park <sangho1206.park@samsung.com>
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

/*********************************************/
/*      Must Translate to AVFoundation       */
/*********************************************/


#import <Cocoa/Cocoa.h>
#import <QTKit/QTKit.h>
#import <CoreAudio/CoreAudio.h>

#include <pthread.h>
#include "qemu-common.h"
#include "maru_camera.h"
#include "maru_camera_convert.h"
#include "videodev2_min.h"
#include "debug_ch.h"

MULTI_DEBUG_CHANNEL(tizen, camera);

static uint32_t support_fmts[] = {
    V4L2_PIX_FMT_YUYV,
    V4L2_PIX_FMT_UYVY,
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

/***********************************
 * Mac camera helper functions
 ***********************************/

/* Convert Core Video format to FOURCC */
static uint32_t corevideo_to_fourcc(uint32_t cv_pix_fmt)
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

@interface MaruCameraDriver : NSObject {
    QTCaptureSession               *mCaptureSession;
    QTCaptureDeviceInput           *mCaptureVideoDeviceInput;
    QTCaptureVideoPreviewOutput    *mCaptureVideoPreviewOutput;

    CVImageBufferRef               mCurrentImageBuffer;
    BOOL mDeviceIsOpened;
    BOOL mCaptureIsStarted;
}

- (id)init;
- (int)startCapture:(int)width setHeight:(int)height;
- (void)stopCapture;
- (int)readFrame:(void *)video_buf;
- (int)setCaptureFormat:(int)width setHeight:(int)height setFormat:(int)format;
- (int)getCaptureFormat:(int)width setHeight:(int)height setFormat:(int)format;
- (BOOL)deviceStatus;

@end

@implementation MaruCameraDriver

- (id)init
{
    BOOL success = NO;
    NSError *error;
    mDeviceIsOpened = NO;
    mCaptureIsStarted = NO;
    NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];

    /* Create the capture session */
    mCaptureSession = [[QTCaptureSession alloc] init];

    /* Find a video device */
    QTCaptureDevice *videoDevice = [QTCaptureDevice defaultInputDeviceWithMediaType:QTMediaTypeVideo];
    success = [videoDevice open:&error];

    /* If a video input device can't be found or opened, try to find and open a muxed input device */
    if (!success) {
        videoDevice = [QTCaptureDevice defaultInputDeviceWithMediaType:QTMediaTypeMuxed];
        success = [videoDevice open:&error];
        [pool release];
        return nil;
    }

    if (!success) {
        videoDevice = nil;
        [pool release];
        return nil;
    }

    if (videoDevice) {
        /* Add the video device to the session as a device input */
        mCaptureVideoDeviceInput = [[QTCaptureDeviceInput alloc] initWithDevice:videoDevice];
        success = [mCaptureSession addInput:mCaptureVideoDeviceInput error:&error];

        if (!success) {
            [pool release];
            return nil;
        }

        mCaptureVideoPreviewOutput = [[QTCaptureVideoPreviewOutput alloc] init];
        success = [mCaptureSession addOutput:mCaptureVideoPreviewOutput error:&error];
        if (!success) {
            [pool release];
            return nil;
        }

        mDeviceIsOpened = YES;
        [mCaptureVideoPreviewOutput setDelegate:self];
        INFO("Camera session bundling successfully!\n");
        [pool release];
        return self;
    } else {
        [pool release];
        return nil;
    }
}

- (int)startCapture:(int)width setHeight:(int)height
{
    int ret = -1;

    if (![mCaptureSession isRunning]) {
        /* Set width & height, using default pixel format to capture */
        NSDictionary *attributes = [NSDictionary dictionaryWithObjectsAndKeys:
                                       [NSNumber numberWithInt:width], (id)kCVPixelBufferWidthKey,
                                       [NSNumber numberWithInt:height], (id)kCVPixelBufferHeightKey,
                                       nil];
        [mCaptureVideoPreviewOutput setPixelBufferAttributes:attributes];
        [mCaptureSession startRunning];
    } else {
        ERR("Capture session is already running, exit\n");
        return ret;
    }

    if ([mCaptureSession isRunning]) {
        while (!mCaptureIsStarted) {
            /* Wait Until Capture is started */
            [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.5]];
        }
        ret = 0;
    }
    return ret;
}

- (void)stopCapture
{
    if ([mCaptureSession isRunning]) {
        [mCaptureSession stopRunning];
        while ([mCaptureSession isRunning]) {
            /* Wait Until Capture is stopped */
            [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.1]];
        }

    }
    mCaptureIsStarted = NO;
}

- (int)readFrame:(void *)video_buf
{
    NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];

    @synchronized (self) {
        if (mCaptureIsStarted == NO) {
            [pool release];
            return 0;
        }
        if (mCurrentImageBuffer != nil) {
            CVPixelBufferLockBaseAddress(mCurrentImageBuffer, 0);
            const uint32_t pixel_format = corevideo_to_fourcc(CVPixelBufferGetPixelFormatType(mCurrentImageBuffer));
            const int frame_width = CVPixelBufferGetWidth(mCurrentImageBuffer);
            const int frame_height = CVPixelBufferGetHeight(mCurrentImageBuffer);
            const size_t frame_size = CVPixelBufferGetBytesPerRow(mCurrentImageBuffer) * frame_height;
            const void *frame_pixels = CVPixelBufferGetBaseAddress(mCurrentImageBuffer);
            const uint32_t dst_format = supported_dst_pixfmts[cur_fmt_idx].fmt;

            TRACE("buffer(%p), pixel_format(%d,%.4s), frame_width(%d), "
                  "frame_height(%d), frame_size(%d)\n",
                  mCurrentImageBuffer, (int)pixel_format,
                  (const char *)&pixel_format, frame_width,
                  frame_height, (int)frame_size);

            /* convert frame to v4l2 format */
            convert_frame(pixel_format, dst_format, frame_width, frame_height,
                          frame_size, (void *)frame_pixels, video_buf);
            CVPixelBufferUnlockBaseAddress(mCurrentImageBuffer, 0);
            [pool release];
            return 1;
        }
    }

    [pool release];
    return -1;
}

- (int)setCaptureFormat:(int)width setHeight:(int)height setFormat:(int)format
{
    int ret = -1;
    NSDictionary *attributes;

    if (mCaptureSession == nil || mCaptureVideoPreviewOutput == nil) {
        ERR("Capture session is not initiated.\n");
        return ret;
    }

    /* Set the pixel buffer attributes before running the capture session */
    if (![mCaptureSession isRunning]) {
        if (format) {
            attributes = [NSDictionary dictionaryWithObjectsAndKeys:
                            [NSNumber numberWithInt:width], (id)kCVPixelBufferWidthKey,
                            [NSNumber numberWithInt:height], (id)kCVPixelBufferHeightKey,
                            [NSNumber numberWithInt:format], (id)kCVPixelBufferPixelFormatTypeKey,
                            nil];
        } else {
            attributes = [NSDictionary dictionaryWithObjectsAndKeys:
                            [NSNumber numberWithInt:width], (id)kCVPixelBufferWidthKey,
                            [NSNumber numberWithInt:height], (id)kCVPixelBufferHeightKey,
                            nil];
        }
        [mCaptureVideoPreviewOutput setPixelBufferAttributes:attributes];
        ret = 0;
    } else {
        ERR("Cannot set pixel buffer attributes when it's running.\n");
        return ret;
    }

    return ret;
}

- (int)getCaptureFormat:(int)width setHeight:(int)height setFormat:(int)format
{
    return 0;
}

/* Get the device bundling status */
- (BOOL)deviceStatus
{
    return mDeviceIsOpened;
}

/* Handle deallocation of memory for your capture objects */

- (void)dealloc
{
    [mCaptureSession release];
    [mCaptureVideoDeviceInput release];
    [mCaptureVideoPreviewOutput release];
    [super dealloc];
}

/* Receive this method whenever the output decompresses and outputs a new video frame */
- (void)captureOutput:(QTCaptureOutput *)captureOutput didOutputVideoFrame:(CVImageBufferRef)videoFrame
     withSampleBuffer:(QTSampleBuffer *)sampleBuffer fromConnection:(QTCaptureConnection *)connection
{
    CVImageBufferRef imageBufferToRelease;
    CVBufferRetain(videoFrame);

    @synchronized (self)
    {
        imageBufferToRelease = mCurrentImageBuffer;
        mCurrentImageBuffer = videoFrame;
        mCaptureIsStarted = YES;
    }
    CVBufferRelease(imageBufferToRelease);
}

@end

/******************************************************************
 **   Maru Camera APIs
 *****************************************************************/

typedef struct MCBackendMac {
    MaruCamBackend base;

    /* Maru camera device object. */
    MaruCameraDriver *driver;

    uint32_t src_fmt;
    uint32_t dst_width;
    uint32_t dst_height;
    uint32_t dst_fmt;
} MCBackendMac;

static int is_streamon(MaruCamState *state)
{
    int st;
    qemu_mutex_lock(&state->thread_mutex);
    st = state->streamon;
    qemu_mutex_unlock(&state->thread_mutex);
    return (st == _MC_THREAD_STREAMON);
}

static void __raise_err_intr(MaruCamState *state)
{
    qemu_mutex_lock(&state->thread_mutex);
    if (state->streamon == _MC_THREAD_STREAMON) {
        state->req_frame = 0; /* clear request */
        state->isr = 0x08;   /* set a error flag of rasing a interrupt */
        qemu_bh_schedule(state->tx_bh);
    }
    qemu_mutex_unlock(&state->thread_mutex);
}

static int backend_mac_read_frame(MaruCamState *state)
{
    int ret;
    void *tmp_buf;
    MCBackendMac *backend = (MCBackendMac *)(state->backend);

    qemu_mutex_lock(&state->thread_mutex);
    if (state->streamon == _MC_THREAD_STREAMON) {
        if (state->req_frame == 0) {
            TRACE("There is no request\n");
            qemu_mutex_unlock(&state->thread_mutex);
            return 0;
        }

        /* Grab the camera frame into temp buffer */
        tmp_buf = state->fb_ptr + state->buf_size * (state->req_frame - 1);
        ret =  [backend->driver readFrame: tmp_buf];
        if (ret < 0) {
            ERR("%s, Capture error\n", __func__);
            qemu_mutex_unlock(&state->thread_mutex);
            __raise_err_intr(state);
            return -1;
        } else if (!ret) {
            qemu_mutex_unlock(&state->thread_mutex);
            return 0;
        }

        state->req_frame = 0; /* clear request */
        state->isr |= 0x01;   /* set a flag of rasing a interrupt */
        qemu_bh_schedule(state->tx_bh);
    } else {
        qemu_mutex_unlock(&state->thread_mutex);
        return -1;
    }
    qemu_mutex_unlock(&state->thread_mutex);
    return 0;
}

/* Worker thread to grab frames to the preview window */
static void *marucam_worker_thread(void *thread_param)
{
    MaruCamState *state = (MaruCamState *)thread_param;
    MCBackendMac *backend = (MCBackendMac *)(state->backend);

    while (1) {
        qemu_mutex_lock(&state->thread_mutex);
        state->streamon = _MC_THREAD_PAUSED;
        qemu_cond_wait(&state->thread_cond, &state->thread_mutex);
        qemu_mutex_unlock(&state->thread_mutex);

        if (state->destroying) {
            break;
        }

        qemu_mutex_lock(&state->thread_mutex);
        state->streamon = _MC_THREAD_STREAMON;
        qemu_mutex_unlock(&state->thread_mutex);
        INFO("Streaming on ......\n");

        /* Loop: capture frame -> convert format -> render to screen */
        while (1) {
            if (is_streamon(state)) {
                if (backend_mac_read_frame(state) < 0) {
                    INFO("Streaming is off ...\n");
                    break;
                } else {
                    /* wait until next frame is avalilable */
                    usleep(22000);
                }
            } else {
                INFO("Streaming is off ...\n");
                break;
            }
        }
    }

    return NULL;
}

int marucam_device_check()
{
    /* FIXME: check the device parameters */
    INFO("[%s][Not Implemented] Checking camera device\n", __func__);
    return 1;
}

/**********************************************
 * MARU camera routines
 **********************************************/
static void backend_mac__init(MaruCamState *state)
{
    state->destroying = false;
    qemu_thread_create(&state->thread_id,
                       MARUCAM_THREAD_NAME,
                       marucam_worker_thread,
                       (void *)state,
                       QEMU_THREAD_JOINABLE);
}

static void backend_mac_reset(MaruCamState *state)
{
}

static void backend_mac_exit(MaruCamState *state)
{
    state->destroying = true;
    qemu_mutex_lock(&state->thread_mutex);
    qemu_cond_signal(&state->thread_cond);
    qemu_mutex_unlock(&state->thread_mutex);
    qemu_thread_join(&state->thread_id);
}

static void backend_mac_open(MaruCamState *state)
{
    MCBackendMac *backend = (MCBackendMac *)(state->backend);

    backend->driver = [[MaruCameraDriver alloc] init];
    if (backend->driver == nil) {
        ERR("Camera device open failed\n");
        [backend->driver dealloc];
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    /* Set default values, TODO: can be smart? */
    backend->dst_height = support_frames[0].height;
    backend->dst_width = support_frames[0].width;
    backend->dst_fmt = support_fmts[0];
    if ([backend->driver setCaptureFormat: backend->dst_width: backend->dst_height: 0] < 0) {
        ERR("Set pixel format failed\n");
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }


    INFO("Opend\n");
}

static void backend_mac_close(MaruCamState *state)
{
    MCBackendMac *backend = (MCBackendMac *)(state->backend);

    if (is_streamon(state)) {
        state->backend->stream_off(state);
    }
    if (backend->driver != nil) {
       [backend->driver dealloc];
    }

    INFO("Closed\n");
}

static void backend_mac_stream_on(MaruCamState *state)
{
    MCBackendMac *backend = (MCBackendMac *)(state->backend);

    state->buf_size = get_sizeimage(backend->dst_fmt,
                                    backend->dst_width,
                                    backend->dst_height);

    INFO("Pixfmt(%c%c%c%c), W:H(%u:%u), buf size(%u)\n",
      (char)(pixfmt), (char)(pixfmt >> 8),
      (char)(pixfmt >> 16), (char)(pixfmt >> 24),
      backend->dst_width, backend->dst_height, state->buf_size);
    INFO("Starting preview\n");

    if (backend->driver == nil) {
        ERR("%s: Start capture failed: invaild device", __func__);
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    [backend->driver startCapture: width: height];

    /* Enable the condition to capture frames now */
    qemu_mutex_lock(&state->thread_mutex);
    qemu_cond_signal(&state->thread_cond);
    qemu_mutex_unlock(&state->thread_mutex);

    while (!is_streamon(state)) {
        usleep(10000);
    }

    INFO("Streaming on ......\n");
}

static void backend_mac_stream_off(MaruCamState *state)
{
    MCBackendMac *backend = (MCBackendMac *)(state->backend);

    INFO("...... Streaming off\n");
    if (is_streamon(state)) {
        qemu_mutex_lock(&state->thread_mutex);
        state->streamon = _MC_THREAD_STREAMOFF;
        qemu_mutex_unlock(&state->thread_mutex);

        while (is_streamon(state)) {
            usleep(10000);
        }
    }

    if (backend->driver != nil) {
        [backend->driver stopCapture];
    }
    state->buf_size = 0;

    INFO("Stopping preview\n");
}

static void backend_mac_s_parm(MaruCamState *state)
{
    /* We use default FPS of the webcam */
}

static void backend_mac_g_parm(MaruCamState *state)
{
    struct v4l2_captureparm *cp =
            (struct v4l2_captureparm *)state->io_ptr->data;
    /* We use default FPS of the webcam
     * return a fixed value on guest ini file (1/30).
     */
    cp->capability = V3L2_CAP_TIMEPERFRAME;
    cp->timeperframe.numerator = 1;
    cp->timeperframe.denominator = 30;
}

static void backend_mac_s_fmt(MaruCamState *state)
{
    uint32_t pidx, fidx;
    struct v4l2_format *f = (struct v4l2_format *)state->io_ptr->data;
    MCBackendMac *backend = (MCBackendMac *)(state->backend);

    TRACE("Set format: w:h(%u:%u), pixfmt(%u, %.4s)\n",
          f->fmt.pix.width, f->fmt.pix.height, f->fmt.pix.pixelformat,
          (const char*)&(f->fmt.pix.pixelformat));

    for (fidx = 0; fidx < ARRAY_SIZE(support_frames); fidx++) {
        if ((support_frames[fidx].width == f->fmt.pix.width) &&
            (support_frames[fidx].height == f->fmt.pix.height)) {
            break;
        }
    }
    if (fidx == ARRAY_SIZE(support_frames)) {
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }
    for (pidx = 0; pidx < ARRAY_SIZE(support_fmts); pidx++) {
        if (support_fmts[pidx] == f->fmt.pix.pixelformat) {
            TRACE("pixfmt index is match: index(%u)\n", pidx);
            break;
        }
    }
    if (pidx == ARRAY_SIZE(support_fmts)) {
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    if ((backend->dst_width != f->fmt.pix.width) &&
        (backend->dst_height != f->fmt.pix.height)) {
        if ([backend->driver setCaptureFormat: f->fmt.pix.width: f->fmt.pix.height: 0] < 0) {
            ERR("Set pixel format failed\n");
            state->io_ptr->err_code = EINVAL;
            state->io_ptr->ret_val = -1;
            return;
        }
    }

    f->fmt.pix.width = backend->dst_width = support_frames[fidx].width;
    f->fmt.pix.height = backend->dst_height = support_frames[fidx].height;
    f->fmt.pix.pixelformat = backend->dst_fmt = support_fmts[pidx];

    f->fmt.pix.field = V4L2_FIELD_NONE;
    f->fmt.pix.bytesperline = get_bytesperline(backend->dst_fmt,
                                               backend->dst_width);
    f->fmt.pix.sizeimage = get_sizeimage(backend->dst_fmt,
                                         backend->dst_width,
                                         backend->dst_height);
    f->fmt.pix.colorspace = 0;
    f->fmt.pix.priv = 0;

    TRACE("Set the format: w:h(%dx%d), fmt(0x%x), "
          "bytesperline(%d), sizeimage(%d), colorspace(%d)\n",
          f->fmt.pix.width, f->fmt.pix.height,
          f->fmt.pix.pixelformat, f->fmt.pix.bytesperline,
          f->fmt.pix.sizeimage, f->fmt.pix.colorspace);
}

static void backend_mac_g_fmt(MaruCamState *state)
{
    struct v4l2_format *f = (struct v4l2_format *)state->io_ptr->data;
    MCBackendMac *backend = (MCBackendMac *)(state->backend);

    f->fmt.pix.width = backend->dst_width;
    f->fmt.pix.height = backend->dst_height;
    f->fmt.pix.pixelformat = backend->dst_fmt;
    f->fmt.pix.field = V4L2_FIELD_NONE;
    f->fmt.pix.bytesperline = get_bytesperline(backend->dst_fmt,
                                               backend->dst_width);
    f->fmt.pix.sizeimage = get_sizeimage(backend->dst_fmt,
                                         backend->dst_width,
                                         backend->dst_height);
    f->fmt.pix.colorspace = 0;
    f->fmt.pix.priv = 0;

    TRACE("Get the format: w:h(%dx%d), fmt(0x%x), "
          "bytesperline(%d), sizeimage(%d), colorspace(%d)\n",
          f->fmt.pix.width, f->fmt.pix.height,
          f->fmt.pix.pixelformat, f->fmt.pix.bytesperline,
          f->fmt.pix.sizeimage, f->fmt.pix.colorspace);
}

static void backend_mac_try_fmt(MaruCamState *state)
{
    uint32_t i;
    struct v4l2_format *f = (struct v4l2_format *)state->io_ptr->data;

    for (i = 0; i < ARRAY_SIZE(support_frames); i++) {
        if ((support_frames[i].width == f->fmt.pix.width) &&
                (support_frames[i].height == f->fmt.pix.height)) {
            break;
        }
    }
    if (i == ARRAY_SIZE(support_frames)) {
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }
    for (i = 0; i < ARRAY_SIZE(support_fmts); i++) {
        if (support_fmts[i] == f->fmt.pix.pixelformat) {
            break;
        }
    }
    if (i == ARRAY_SIZE(support_fmts)) {
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    f->fmt.pix.field = V4L2_FIELD_NONE;
    f->fmt.pix.bytesperline = get_bytesperline(f->fmt.pix.pixelformat,
                                               f->fmt.pix.width);
    f->fmt.pix.sizeimage = get_sizeimage(f->fmt.pix.pixelformat,
                                         f->fmt.pix.width,
                                         f->fmt.pix.height);
    f->fmt.pix.colorspace = 0;
    f->fmt.pix.priv = 0;

    TRACE("Check the format: w:h(%dx%d), pix_fmt(0x%x), "
          "bytesperline(%d), sizeimage(%d), colorspace(%d)\n",
          f->fmt.pix.width, f->fmt.pix.height,
          f->fmt.pix.pixelformat, f->fmt.pix.bytesperline,
          f->fmt.pix.sizeimage, f->fmt.pix.colorspace);
}

/* Get specific pixelformat description */
static void backend_mac_enum_fmt(MaruCamState *state)
{
    struct v4l2_fmtdesc *f = (struct v4l2_fmtdesc *)state->io_ptr->data;

    if (f->index >= ARRAY_SIZE(support_fmts)) {
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    f->flags = 0; /* flags = NONE */
    f->pixelformat = support_fmts[f->index];

    /* set description */
    switch (support_fmts[f->index]) {
    case V4L2_PIX_FMT_YUYV:
        pstrcpy((char *)f->description, sizeof(f->description), "YUYV");
        break;
    case V4L2_PIX_FMT_YUV420:
        pstrcpy((char *)f->description, sizeof(f->description), "YU12");
        break;
    case V4L2_PIX_FMT_YVU420:
        pstrcpy((char *)f->description, sizeof(f->description), "YV12");
        break;
    default:
        ERR("Invalid fixel format\n");
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        break;
    }
}

/*
 * QTKit don't support setting brightness, contrast, saturation & sharpness
 */
static void backend_mac_query_ctrl(MaruCamState *state)
{
    uint32_t i;
    struct v4l2_queryctrl *qc = (struct v4l2_queryctrl *)state->io_ptr->data;
    MCBackendMac *backend = (MCBackendMac *)(state->backend);

    /* NOTICE: Tizen MMFW hardcoded for control name
               Do Not Modified the name
    */
    switch (qc->id) {
    case V4L2_CID_BRIGHTNESS:
        TRACE("Query : BRIGHTNESS\n");
        pstrcpy((char *)qc->name, sizeof(qc->name), "brightness");
        i = 0;
        break;
    case V4L2_CID_CONTRAST:
        TRACE("Query : CONTRAST\n");
        pstrcpy((char *)qc->name, sizeof(qc->name), "contrast");
        i = 1;
        break;
    case V4L2_CID_SATURATION:
        TRACE("Query : SATURATION\n");
        pstrcpy((char *)qc->name, sizeof(qc->name), "saturation");
        i = 2;
        break;
    case V4L2_CID_SHARPNESS:
        TRACE("Query : SHARPNESS\n");
        pstrcpy((char *)qc->name, sizeof(qc->name), "sharpness");
        i = 3;
        break;
    default:
        ERR("Invalid control ID\n");
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    /* set fixed values by FW configuration file */
    qc->minimum = MARUCAM_CTRL_VALUE_MIN;    /* minimum */
    qc->maximum = MARUCAM_CTRL_VALUE_MAX;    /* maximum */
    qc->step = MARUCAM_CTRL_VALUE_STEP;   /* step */
    qc->default_value = MARUCAM_CTRL_VALUE_MID;    /* default_value */
    qc->flags = V4L2_CTRL_FLAG_SLIDER;
}

static void backend_mac_s_ctrl(MaruCamState *state)
{
    INFO("[%s][Not Implemented] QTKit don't support setting "
         " brightness, contrast, saturation & sharpness\n", __func__);
}

static void backend_mac_g_ctrl(MaruCamState *state)
{
    INFO("[%s][Not Implemented] QTKit don't support getting "
         " brightness, contrast, saturation & sharpness\n", __func__);
}

/* Get frame width & height */
static void backend_mac_enum_fsizes(MaruCamState *state)
{
    uint32_t i;
    struct v4l2_frmsizeenum *fsize =
            (struct v4l2_frmsizeenum *)state->io_ptr->data;

    if (fsize->index >= ARRAY_SIZE(support_frames)) {
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }
    for (i = 0; i < ARRAY_SIZE(support_fmts); i++) {
        if (support_fmts[i] == fsize->pixel_format) {
            break;
        }
    }

    if (i == ARRAY_SIZE(support_fmts)) {
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }

    fsize->type = V4L2_FRMSIZE_TYPE_DISCRETE;
    fsize->discrete.width = support_frames[fsize->index].width;
    fsize->discrete.height = support_frames[fsize->index].height;
}

static void backend_mac_enum_fintv(MaruCamState *state)
{
    struct v4l2_frmivalenum *fival =
            (struct v4l2_frmivalenum *)state->io_ptr->data;

    /* switch by index) */
    switch (fival->index) {
    case 0:
        /* we only use 1/30 frame interval */
        fival->type = V4L2_FRMIVAL_TYPE_DISCRETE;
        fival->discrete.numerator = 1;
        fival->discrete.denominator = 30;
        break;
    default:
        state->io_ptr->err_code = EINVAL;
        state->io_ptr->ret_val = -1;
        return;
    }
}

MaruCamBackend *marucam_backend_create(MaruCamState *state)
{
    MCBackendMac *backend_mac;

    backend_mac = g_new0(MCBackendMac, 1);

    backend_mac->base.state               = state;
    backend_mac->base.init                = backend_mac_init;
    backend_mac->base.reset               = backend_mac_reset;
    backend_mac->base.release             = backend_mac_release;
    backend_mac->base.open                = backend_mac_open;
    backend_mac->base.close               = backend_mac_close;
    backend_mac->base.stream_on           = backend_mac_stream_on;
    backend_mac->base.stream_off          = backend_mac_stream_off;
    backend_mac->base.enum_fmt            = backend_mac_enum_fmt;
    backend_mac->base.try_fmt             = backend_mac_try_fmt;
    backend_mac->base.s_fmt               = backend_mac_s_fmt;
    backend_mac->base.g_fmt               = backend_mac_g_fmt;
    backend_mac->base.s_parm              = backend_mac_s_parm;
    backend_mac->base.g_parm              = backend_mac_g_parm;
    backend_mac->base.query_ctrl          = backend_mac_query_ctrl;
    backend_mac->base.s_ctrl              = backend_mac_s_ctrl;
    backend_mac->base.g_ctrl              = backend_mac_g_ctrl;
    backend_mac->base.enum_framesizes     = backend_mac_enum_fsizes;
    backend_mac->base.enum_frameintervals = backend_mac_enum_fintv;

    return &backend_mac->base;
}
