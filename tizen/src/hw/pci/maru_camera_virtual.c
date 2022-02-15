/*
 * Implementation of MARU Virtual Camera device by PCI bus
 *
 * Copyright (c) 2015 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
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
 * with Qt5 QImage class
 */

#include "qemu/osdep.h"
#include "qemu-common.h"
#include "qemu/timer.h"
#include "qemu/cutils.h"
#include "sysemu/kvm.h"
#include "emul_state.h"
#include "maru_camera.h"
#include "videodev2_min.h"
#include "maru_camera_convert.h"
#include "maru_camera_image.h"
#include "debug_ch.h"

MULTI_DEBUG_CHANNEL(tizen, camera);

/* Controls the frame rate
   Delay time for the next image display */
#define MC_DEFAULT_MS 100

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

struct MCControls {
    uint32_t id;
    int32_t min;
    int32_t max;
    int32_t step;
    int32_t init_val;
    int32_t cur_val;
};

enum {
    VC_CID_BRIGHTNESS, /* V4L2_CID_BRIGHTNESS */
    VC_CID_CONTRAST,   /* V4L2_CID_CONTRAST */
    VC_CID_SATURATION, /* V4L2_CID_SATURATION */
    VC_CID_SHARPNESS,  /* V4L2_CID_SHARPNESS */
    VC_CID_MAX,
};

static uint32_t idx_to_cid[VC_CID_MAX] = {
    V4L2_CID_BRIGHTNESS,
    V4L2_CID_CONTRAST,
    V4L2_CID_SATURATION,
    V4L2_CID_SHARPNESS,
};

typedef struct MCBuffer {
    void *data;
    size_t size;
} MCBuffer;

struct MCStoredFrame {
    void *data;
    uint32_t pixelformat;
    uint32_t width;
    uint32_t height;
    uint32_t size;
};

typedef struct MCBackendVirt {
    MaruCamBackend base;

    QEMUTimer *timer;
    struct MCControls ctrl_tbl[VC_CID_MAX];
    uint32_t src_fmt;
    uint32_t dst_fmt;
    uint32_t width;
    uint32_t height;
    void *imagemgr;
} MCBackendVirt;

static void backend_virt_reset_ctrls(MCBackendVirt *backend)
{
    uint32_t i;
    for (i = 0; i < VC_CID_MAX; i++) {
        backend->ctrl_tbl[i].id = idx_to_cid[i];
        backend->ctrl_tbl[i].min = MARUCAM_CTRL_VALUE_MIN;
        backend->ctrl_tbl[i].max = MARUCAM_CTRL_VALUE_MAX;
        backend->ctrl_tbl[i].step = MARUCAM_CTRL_VALUE_STEP;
        backend->ctrl_tbl[i].init_val = MARUCAM_CTRL_VALUE_MID;
        backend->ctrl_tbl[i].cur_val = MARUCAM_CTRL_VALUE_MID;
    }
}

static int is_streamon(MaruCamState *state)
{
    int st;
    qemu_mutex_lock(&state->thread_mutex);
    st = state->streamon;
    qemu_mutex_unlock(&state->thread_mutex);
    return (st == _MC_THREAD_STREAMON);
}

static void backend_virt_update(void *opaque)
{
    void *src_buf, *dst_buf;
    MaruCamState *state = (MaruCamState *)opaque;
    MCBackendVirt *backend = (MCBackendVirt *)(state->backend);

    qemu_mutex_lock(&state->thread_mutex);
    if (state->streamon) {
        if (state->req_frame == 0) {
            TRACE("there is no request\n");
            goto update_out;
        }
        src_buf = imagemgr_get_data(backend->imagemgr);
        if (src_buf == NULL) {
            ERR("[%s:%d] Failed to get buffer\n", __func__, __LINE__);
            goto update_out;
        }

        dst_buf = state->fb_ptr + state->buf_size * (state->req_frame - 1);
        if (convert_frame(backend->src_fmt, backend->dst_fmt,
                      backend->width, backend->height,
                      (size_t)state->buf_size, src_buf, dst_buf, false) > 0) {
            ERR("[%s:%d] Failed to convert buffer\n", __func__, __LINE__);
            goto update_out;
        }
        state->req_frame = 0; /* clear request */
        state->isr |= 0x01;   /* set a flag of rasing a interrupt */
        qemu_bh_schedule(state->tx_bh);
    }
update_out:
    qemu_mutex_unlock(&state->thread_mutex);

    timer_mod(backend->timer,
              qemu_clock_get_ms(QEMU_CLOCK_REALTIME) + MC_DEFAULT_MS);
}

static void *manager_init_func(void *thread_param)
{
    MaruCamState *state = (MaruCamState *)thread_param;
    MCBackendVirt *backend = (MCBackendVirt *)(state->backend);

    backend->imagemgr = imagemgr_create(backend);

    if (state->path && state->path[0] != '\0') {
        /* using the image data from input files including default images */
        imagemgr_init(backend->imagemgr, state->path);
    } else {
        /* using the image data to be generated internally */
        imagemgr_init(backend->imagemgr, NULL);
    }

    backend->height = support_frames[0].height;
    backend->width = support_frames[0].width;
    backend->dst_fmt = support_fmts[0];
    backend->src_fmt = V4L2_PIX_FMT_RGB24;

    imagemgr_prepare(backend->imagemgr);
    imagemgr_set_resolution(backend->imagemgr,
                            backend->width,
                            backend->height);

    return NULL;
}

static void backend_virt_init(MaruCamState *state)
{
    qemu_thread_create(&state->thread_id,
                       "marucam-init-virtual",
                       manager_init_func,
                       (void *)state,
                       QEMU_THREAD_DETACHED);
}

static void backend_virt_reset(MaruCamState *state)
{
    MCBackendVirt *backend = (MCBackendVirt *)(state->backend);

    imagemgr_reset(backend->imagemgr);
}

static void backend_virt_release(MaruCamState *state)
{
    MCBackendVirt *backend = (MCBackendVirt *)(state->backend);

    imagemgr_release(backend->imagemgr);
    g_free(backend);
    backend = NULL;
}

static void backend_virt_open(MaruCamState *state)
{
    MCBackendVirt *backend = (MCBackendVirt *)(state->backend);

    if (backend->imagemgr == NULL) {
        ERR("There is no camera engine\n");
        state->ret_val = ENODEV;
        return;
    }

    INFO("Opened\n");
    backend->timer = timer_new_ms(QEMU_CLOCK_REALTIME,
                                  backend_virt_update,
                                  state);

    /* Set default values */
    backend->height = support_frames[0].height;
    backend->width = support_frames[0].width;
    backend->dst_fmt = support_fmts[0];

    backend_virt_reset_ctrls(backend);
}

static void backend_virt_close(MaruCamState *state)
{
    MCBackendVirt *backend = (MCBackendVirt *)(state->backend);

    if (is_streamon(state)) {
        state->backend->stream_off(state);
    }

    timer_free(backend->timer);
    backend->timer = NULL;

    INFO("Closed\n");
}

static void backend_virt_stream_on(MaruCamState *state)
{
    uint32_t width, height, pixfmt;
    MCBackendVirt *backend = (MCBackendVirt *)(state->backend);

    width = backend->width;
    height = backend->height;
    pixfmt = backend->dst_fmt;
    state->buf_size = get_sizeimage(pixfmt, width, height);

    INFO("Pixfmt(%c%c%c%c), W:H(%d:%d), buf size(%u)\n",
         (char)(pixfmt), (char)(pixfmt >> 8),
         (char)(pixfmt >> 16), (char)(pixfmt >> 24),
         width, height, state->buf_size);
    INFO("Starting preview\n");

    timer_mod(backend->timer,
              qemu_clock_get_ms(QEMU_CLOCK_REALTIME) + MC_DEFAULT_MS);

    qemu_mutex_lock(&state->thread_mutex);
    state->streamon = _MC_THREAD_STREAMON;
    qemu_mutex_unlock(&state->thread_mutex);

    INFO("Streaming on ......\n");
}

static void backend_virt_stream_off(MaruCamState *state)
{
    MCBackendVirt *backend = (MCBackendVirt *)(state->backend);

    INFO("...... Streaming off\n");
    qemu_mutex_lock(&state->thread_mutex);
    state->streamon = _MC_THREAD_STREAMOFF;
    qemu_mutex_unlock(&state->thread_mutex);

    state->buf_size = 0;

    INFO("Stopping preview\n");
    timer_del(backend->timer);
}


static void backend_virt_s_parm(MaruCamState *state)
{
}

static void backend_virt_g_parm(MaruCamState *state)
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

static void backend_virt_s_fmt(MaruCamState *state)
{
    uint32_t pidx, fidx;
    MCBackendVirt *backend = (MCBackendVirt *)(state->backend);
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

    f->width = backend->width = support_frames[fidx].width;
    f->height = backend->height = support_frames[fidx].height;
    f->pixelformat = backend->dst_fmt = support_fmts[pidx];

    f->field = V4L2_FIELD_NONE;
    f->bytesperline = get_bytesperline(backend->dst_fmt,
                                       backend->width);
    f->sizeimage = get_sizeimage(backend->dst_fmt,
                                 backend->width,
                                 backend->height);
    f->colorspace = 0;
    f->priv = 0;

    imagemgr_set_resolution(backend->imagemgr,
                            backend->width,
                            backend->height);

    TRACE("Set the format: w:h(%dx%d), fmt(0x%x), "
          "bytesperline(%d), sizeimage(%d), colorspace(%d)\n",
          f->width, f->height, f->pixelformat, f->bytesperline,
          f->sizeimage, f->colorspace);
}

static void backend_virt_g_fmt(MaruCamState *state)
{
    MCBackendVirt *backend = (MCBackendVirt *)(state->backend);
    struct v4l2_pix_format *f = (struct v4l2_pix_format *)state->io_ptr;

    f->width = backend->width;
    f->height = backend->height;
    f->pixelformat = backend->dst_fmt;
    f->field = V4L2_FIELD_NONE;
    f->bytesperline = get_bytesperline(backend->dst_fmt,
                                       backend->width);
    f->sizeimage = get_sizeimage(backend->dst_fmt,
                                 backend->width,
                                 backend->height);
    f->colorspace = 0;
    f->priv = 0;

    TRACE("Get the format: w:h(%dx%d), fmt(0x%x), "
          "bytesperline(%d), sizeimage(%d), colorspace(%d)\n",
          f->width, f->height, f->pixelformat, f->bytesperline,
          f->sizeimage, f->colorspace);
}

static void backend_virt_try_fmt(MaruCamState *state)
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

static void backend_virt_enum_fmt(MaruCamState *state)
{
    struct v4l2_fmtdesc *f = (struct v4l2_fmtdesc *)state->io_ptr;

    if (f->index >= ARRAY_SIZE(support_fmts)) {
        state->ret_val = EINVAL;
        return;
    }

    f->flags = 0; /* flags = NONE */
    f->pixelformat = support_fmts[f->index]; /* pixelformat */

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

static void backend_virt_query_ctrl(MaruCamState *state)
{
    struct v4l2_queryctrl *qc = (struct v4l2_queryctrl *)state->io_ptr;

    /* NOTICE: Tizen MMFW hardcoded for control name
               Do Not Modified the name
    */
    switch (qc->id) {
    case V4L2_CID_BRIGHTNESS:
        TRACE("Query : BRIGHTNESS\n");
        pstrcpy((char *)qc->name, sizeof(qc->name), "brightness");
        break;
    case V4L2_CID_CONTRAST:
        TRACE("Query : CONTRAST\n");
        pstrcpy((char *)qc->name, sizeof(qc->name), "contrast");
        break;
    case V4L2_CID_SATURATION:
        TRACE("Query : SATURATION\n");
        pstrcpy((char *)qc->name, sizeof(qc->name), "saturation");
        break;
    case V4L2_CID_SHARPNESS:
        TRACE("Query : SHARPNESS\n");
        pstrcpy((char *)qc->name, sizeof(qc->name), "sharpness");
        break;
    default:
        ERR("[%s] Invalid control ID: 0x%x\n", __func__, qc->id);
        state->ret_val = EINVAL;
        return;
    }

    /* set fixed values by FW configuration file */
    qc->minimum = MARUCAM_CTRL_VALUE_MIN;    /* minimum */
    qc->maximum = MARUCAM_CTRL_VALUE_MAX;    /* maximum */
    qc->step = MARUCAM_CTRL_VALUE_STEP;   /* step */
    qc->default_value = MARUCAM_CTRL_VALUE_MID;    /* default_value */
    qc->flags = V4L2_CTRL_FLAG_SLIDER;

    TRACE("Query Control: id(0x%x), name(%s), min(%d), max(%d), step(%d), "
          "def_value(%d), flags(0x%x)\n",
          qc->id, qc->name, qc->minimum, qc->maximum,
          qc->step, qc->default_value, qc->flags);
}

static void backend_virt_s_ctrl(MaruCamState *state)
{
    uint32_t i;
    struct v4l2_control *ctrl = (struct v4l2_control *)state->io_ptr;
    MCBackendVirt *backend = (MCBackendVirt *)(state->backend);

    switch (ctrl->id) {
    case V4L2_CID_BRIGHTNESS:
        i = VC_CID_BRIGHTNESS;
        TRACE("%d is set to the value of the BRIGHTNESS\n", ctrl->value);
        break;
    case V4L2_CID_CONTRAST:
        i = VC_CID_CONTRAST;
        TRACE("%d is set to the value of the CONTRAST\n", ctrl->value);
        break;
    case V4L2_CID_SATURATION:
        i = VC_CID_SATURATION;
        TRACE("%d is set to the value of the SATURATION\n", ctrl->value);
        break;
    case V4L2_CID_SHARPNESS:
        i = VC_CID_SHARPNESS;
        TRACE("%d is set to the value of the SHARPNESS\n", ctrl->value);
        break;
    default:
        ERR("[%s] Not supported control: 0x%x\n", __func__, ctrl->id);
        state->ret_val = EINVAL;
        return;
    }
    backend->ctrl_tbl[i].cur_val = ctrl->value;
    imagemgr_adjust_ctrl(backend->imagemgr, ctrl->id, ctrl->value);
}

static void backend_virt_g_ctrl(MaruCamState *state)
{
    uint32_t i;
    struct v4l2_control *ctrl = (struct v4l2_control *)state->io_ptr;
    MCBackendVirt *backend = (MCBackendVirt *)(state->backend);

    switch (ctrl->id) {
    case V4L2_CID_BRIGHTNESS:
        i = VC_CID_BRIGHTNESS;
        TRACE("Gets the value of the BRIGHTNESS\n");
        break;
    case V4L2_CID_CONTRAST:
        i = VC_CID_CONTRAST;
        TRACE("Gets the value of the CONTRAST\n");
        break;
    case V4L2_CID_SATURATION:
        i = VC_CID_SATURATION;
        TRACE("Gets the value of the SATURATION\n");
        break;
    case V4L2_CID_SHARPNESS:
        i = VC_CID_SHARPNESS;
        TRACE("Gets the value of the SHARPNESS\n");
        break;
    default:
        ERR("[%s] Not supported control: 0x%x\n", __func__, ctrl->id);
        state->ret_val = EINVAL;
        return;
    }

    ctrl->value = backend->ctrl_tbl[i].cur_val;
    TRACE("Value: %d\n", ctrl->value);
}

static void backend_virt_enum_fsizes(MaruCamState *state)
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

static void backend_virt_enum_fintv(MaruCamState *state)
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

MaruCamBackend *marucam_virtual_backend_create(MaruCamState *state)
{
    MCBackendVirt *backend_virt;

    backend_virt = g_new0(MCBackendVirt, 1);
    if (backend_virt == NULL) {
        ERR("Failed to allocate memory for the virtual backend\n");
        return NULL;
    }


    backend_virt->base.state               = state;
    backend_virt->base.init                = backend_virt_init;
    backend_virt->base.reset               = backend_virt_reset;
    backend_virt->base.release             = backend_virt_release;
    backend_virt->base.open                = backend_virt_open;
    backend_virt->base.close               = backend_virt_close;
    backend_virt->base.stream_on           = backend_virt_stream_on;
    backend_virt->base.stream_off          = backend_virt_stream_off;
    backend_virt->base.enum_fmt            = backend_virt_enum_fmt;
    backend_virt->base.try_fmt             = backend_virt_try_fmt;
    backend_virt->base.s_fmt               = backend_virt_s_fmt;
    backend_virt->base.g_fmt               = backend_virt_g_fmt;
    backend_virt->base.s_parm              = backend_virt_s_parm;
    backend_virt->base.g_parm              = backend_virt_g_parm;
    backend_virt->base.query_ctrl          = backend_virt_query_ctrl;
    backend_virt->base.s_ctrl              = backend_virt_s_ctrl;
    backend_virt->base.g_ctrl              = backend_virt_g_ctrl;
    backend_virt->base.enum_framesizes     = backend_virt_enum_fsizes;
    backend_virt->base.enum_frameintervals = backend_virt_enum_fintv;

    return &backend_virt->base;
}
