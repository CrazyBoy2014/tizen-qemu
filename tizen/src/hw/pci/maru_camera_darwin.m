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
#import <AVFoundation/AVFoundation.h>

#include "qemu/osdep.h"
#include "qemu/cutils.h"
#include "qemu-common.h"
#include "maru_camera.h"
#include "maru_camera_convert.h"
#include "videodev2_min.h"
// #include "debug_ch.h"

// MULTI_DEBUG_CHANNEL(tizen, camera);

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

/***********************************
 * Mac camera helper functions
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
        return V4L2_PIX_FMT_BGR24;
    default:
        ERR("Unknown pixel format '%.4s'\n", (const char *)&cv_pix_fmt);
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
                void *tmp_buf = mBase->fb_ptr +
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

typedef struct MCBackendMac {
    MaruCamBackend base;

    /* Maru camera device object. */
    MaruCameraDriver *driver;

    uint32_t dst_width;
    uint32_t dst_height;
    uint32_t dst_fmt;
} MCBackendMac;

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

int marucam_device_check()
{
    /* FIXME: check the device parameters */
    SInt32 versMaj, versMin, versBugFix;
    Gestalt(gestaltSystemVersionMajor, &versMaj);
    Gestalt(gestaltSystemVersionMinor, &versMin);
    Gestalt(gestaltSystemVersionBugFix, &versBugFix);

    INFO("Checking camera device: OS X Version: %d.%d.%d\n",
         versMaj, versMin, versBugFix);
    return 1;
}

/**********************************************
 * MARU camera routines
 **********************************************/
static void backend_mac_init(MaruCamState *state)
{
    state->initialized = true;
}

static void backend_mac_reset(MaruCamState *state)
{
    state->backend->close(state);
}

static void backend_mac_release(MaruCamState *state)
{
    MCBackendMac *backend = (MCBackendMac *)(state->backend);
    g_free(backend);
    backend = NULL;
}

static void backend_mac_open(MaruCamState *state)
{
    MCBackendMac *backend = (MCBackendMac *)(state->backend);

    backend->driver = [[MaruCameraDriver alloc] init:state];
    if (backend->driver == nil) {
        ERR("Camera device open failed\n");
        [backend->driver dealloc];
        state->ret_val = EINVAL;
        return;
    }

    /* Set default values, TODO: can be smart? */
    backend->dst_height = support_frames[0].height;
    backend->dst_width = support_frames[0].width;
    backend->dst_fmt = support_fmts[0];
    if ([backend->driver setCaptureFormat:backend->dst_width
                         setHeight:backend->dst_height
                         setFormat:backend->dst_fmt] < 0) {
        ERR("Set pixel format failed\n");
        state->ret_val = EINVAL;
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
        [backend->driver deviceWillClose];
        [backend->driver dealloc];
        backend->driver = nil;
        INFO("Closed\n");
    }
}

static void backend_mac_stream_on(MaruCamState *state)
{
    MCBackendMac *backend = (MCBackendMac *)(state->backend);

    state->buf_size = get_sizeimage(backend->dst_fmt,
                                    backend->dst_width,
                                    backend->dst_height);

    INFO("Pixfmt(%c%c%c%c), W:H(%u:%u), buf size(%u)\n",
      (char)(backend->dst_fmt), (char)(backend->dst_fmt >> 8),
      (char)(backend->dst_fmt >> 16), (char)(backend->dst_fmt >> 24),
      backend->dst_width, backend->dst_height, state->buf_size);
    INFO("Starting preview\n");

    if (backend->driver == nil) {
        ERR("%s: Start capture failed: invaild device", __func__);
        state->ret_val = EINVAL;
        return;
    }

    [backend->driver startCapture];

    set_stream_state(state, _MC_THREAD_STREAMON);
    INFO("Streaming on ......\n");
}

static void backend_mac_stream_off(MaruCamState *state)
{
    MCBackendMac *backend = (MCBackendMac *)(state->backend);

    INFO("...... Streaming off\n");
    if (backend->driver != nil) {
        [backend->driver stopCapture];
    }
    state->buf_size = 0;

    set_stream_state(state, _MC_THREAD_STREAMOFF);
    INFO("Stopping preview\n");
}

static void backend_mac_s_parm(MaruCamState *state)
{
    /* We use default FPS of the webcam */
}

static void backend_mac_g_parm(MaruCamState *state)
{
    struct v4l2_captureparm *cp =
            (struct v4l2_captureparm *)state->io_ptr;
    /* We use default FPS of the webcam
     * return a fixed value on guest ini file (1/30).
     */
    cp->capability = V4L2_CAP_TIMEPERFRAME;
    cp->timeperframe.numerator = 1;
    cp->timeperframe.denominator = 30;
}

static void backend_mac_s_fmt(MaruCamState *state)
{
    uint32_t pidx, fidx;
    MCBackendMac *backend = (MCBackendMac *)(state->backend);
    struct v4l2_pix_format *f = (struct v4l2_pix_format *)state->io_ptr;

    for (fidx = 0; fidx < ARRAY_SIZE(support_frames); fidx++) {
        if ((support_frames[fidx].width == f->width) &&
            (support_frames[fidx].height == f->height)) {
            break;
        }
    }
    if (fidx == ARRAY_SIZE(support_frames)) {
        state->ret_val = EINVAL;
        return;
    }
    for (pidx = 0; pidx < ARRAY_SIZE(support_fmts); pidx++) {
        if (support_fmts[pidx] == f->pixelformat) {
            break;
        }
    }
    if (pidx == ARRAY_SIZE(support_fmts)) {
        state->ret_val = EINVAL;
        return;
    }

    if ((backend->dst_width != f->width) ||
        (backend->dst_height != f->height) ||
        (backend->dst_fmt != f->pixelformat)) {
        if ([backend->driver setCaptureFormat:f->width
                             setHeight:f->height
                             setFormat:f->pixelformat] < 0) {
            ERR("Set pixel format failed\n");
            state->ret_val = EINVAL;
            return;
        }
    }

    f->width = backend->dst_width = support_frames[fidx].width;
    f->height = backend->dst_height = support_frames[fidx].height;
    f->pixelformat = backend->dst_fmt = support_fmts[pidx];

    f->field = V4L2_FIELD_NONE;
    f->bytesperline = get_bytesperline(backend->dst_fmt,
                                       backend->dst_width);
    f->sizeimage = get_sizeimage(backend->dst_fmt,
                                 backend->dst_width,
                                 backend->dst_height);
    f->colorspace = 0;
    f->priv = 0;

    TRACE("Set the format: w:h(%dx%d), fmt(0x%x), "
          "bytesperline(%d), sizeimage(%d), colorspace(%d)\n",
          f->width, f->height, f->pixelformat, f->bytesperline,
          f->sizeimage, f->colorspace);
}

static void backend_mac_g_fmt(MaruCamState *state)
{
    MCBackendMac *backend = (MCBackendMac *)(state->backend);
    struct v4l2_pix_format *f = (struct v4l2_pix_format *)state->io_ptr;

    f->width = backend->dst_width;
    f->height = backend->dst_height;
    f->pixelformat = backend->dst_fmt;
    f->field = V4L2_FIELD_NONE;
    f->bytesperline = get_bytesperline(backend->dst_fmt,
                                       backend->dst_width);
    f->sizeimage = get_sizeimage(backend->dst_fmt,
                                 backend->dst_width,
                                 backend->dst_height);
    f->colorspace = 0;
    f->priv = 0;

    TRACE("Get the format: w:h(%dx%d), fmt(0x%x), "
          "bytesperline(%d), sizeimage(%d), colorspace(%d)\n",
          f->width, f->height, f->pixelformat, f->bytesperline,
          f->sizeimage, f->colorspace);
}

static void backend_mac_try_fmt(MaruCamState *state)
{
    uint32_t i;
    struct v4l2_pix_format *f = (struct v4l2_pix_format *)state->io_ptr;

    for (i = 0; i < ARRAY_SIZE(support_frames); i++) {
        if ((support_frames[i].width == f->width) &&
                (support_frames[i].height == f->height)) {
            break;
        }
    }
    if (i == ARRAY_SIZE(support_frames)) {
        state->ret_val = EINVAL;
        return;
    }
    for (i = 0; i < ARRAY_SIZE(support_fmts); i++) {
        if (support_fmts[i] == f->pixelformat) {
            break;
        }
    }
    if (i == ARRAY_SIZE(support_fmts)) {
        state->ret_val = EINVAL;
        return;
    }

    f->field = V4L2_FIELD_NONE;
    f->bytesperline = get_bytesperline(f->pixelformat,
                                       f->width);
    f->sizeimage = get_sizeimage(f->pixelformat,
                                 f->width,
                                 f->height);
    f->colorspace = 0;
    f->priv = 0;

    TRACE("Check the format: w:h(%dx%d), pix_fmt(0x%x), "
          "bytesperline(%d), sizeimage(%d), colorspace(%d)\n",
          f->width, f->height, f->pixelformat, f->bytesperline,
          f->sizeimage, f->colorspace);
}

/* Get specific pixelformat description */
static void backend_mac_enum_fmt(MaruCamState *state)
{
    struct v4l2_fmtdesc *f = (struct v4l2_fmtdesc *)state->io_ptr;

    if (f->index >= ARRAY_SIZE(support_fmts)) {
        state->ret_val = EINVAL;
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
        state->ret_val = EINVAL;
        break;
    }
}

/*
 * QTKit don't support setting brightness, contrast, saturation & sharpness
 */
static void backend_mac_query_ctrl(MaruCamState *state)
{
    uint32_t i;
    struct v4l2_queryctrl *qc = (struct v4l2_queryctrl *)state->io_ptr;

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
        state->ret_val = EINVAL;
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
    INFO("[%s][Not Implemented] AVFoundation don't support setting "
         " brightness, contrast, saturation & sharpness\n", __func__);
}

static void backend_mac_g_ctrl(MaruCamState *state)
{
    INFO("[%s][Not Implemented] AVFoundation don't support getting "
         " brightness, contrast, saturation & sharpness\n", __func__);
}

/* Get frame width & height */
static void backend_mac_enum_fsizes(MaruCamState *state)
{
    uint32_t i;
    struct v4l2_frmsizeenum *fsize =
            (struct v4l2_frmsizeenum *)state->io_ptr;

    if (fsize->index >= ARRAY_SIZE(support_frames)) {
        state->ret_val = EINVAL;
        return;
    }
    for (i = 0; i < ARRAY_SIZE(support_fmts); i++) {
        if (support_fmts[i] == fsize->pixel_format) {
            break;
        }
    }

    if (i == ARRAY_SIZE(support_fmts)) {
        state->ret_val = EINVAL;
        return;
    }

    fsize->type = V4L2_FRMSIZE_TYPE_DISCRETE;
    fsize->discrete.width = support_frames[fsize->index].width;
    fsize->discrete.height = support_frames[fsize->index].height;
}

static void backend_mac_enum_fintv(MaruCamState *state)
{
    struct v4l2_frmivalenum *fival =
            (struct v4l2_frmivalenum *)state->io_ptr;

    /* switch by index) */
    switch (fival->index) {
    case 0:
        /* we only use 1/30 frame interval */
        fival->type = V4L2_FRMIVAL_TYPE_DISCRETE;
        fival->discrete.numerator = 1;
        fival->discrete.denominator = 30;
        break;
    default:
        state->ret_val = EINVAL;
        return;
    }
}

MaruCamBackend *marucam_native_backend_create(MaruCamState *state)
{
    MCBackendMac *backend_mac;

    backend_mac = g_new0(MCBackendMac, 1);
    if (backend_mac == NULL) {
        ERR("Failed to allocate memory for the native backend\n");
        return NULL;
    }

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
