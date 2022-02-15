/*
 * Implementation of MARU Virtual Camera device by PCI bus on Linux.
 *
 * Copyright (c) 2011 - 2013 Samsung Electronics Co., Ltd All Rights Reserved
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
 */

#include "qemu/osdep.h"
#include "qemu-common.h"
#include "qemu/cutils.h"
#include "sysemu/kvm.h"
#include "maru_camera.h"
#include "debug_ch.h"

#include <linux/videodev2.h>

#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/mman.h>

#include <libv4l2.h>
#include <libv4lconvert.h>

MULTI_DEBUG_CHANNEL(tizen, camera);

#define CLEAR(x) memset(&(x), 0, sizeof(x))

#define MARUCAM_DEFAULT_BUFFER_COUNT    4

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
    uint32_t hit;
    int32_t min;
    int32_t max;
    int32_t step;
    int32_t init_val;
};

static struct MCControls ctrl_tbl[] = {
    { V4L2_CID_BRIGHTNESS, 0, },
    { V4L2_CID_CONTRAST, 0, },
    { V4L2_CID_SATURATION, 0, },
    { V4L2_CID_SHARPNESS, 0, },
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

typedef struct MCBackendV4l2 {
    MaruCamBackend base;

    char dev_name[16];
    int fd;
    int convert_trial;
    int ready_count;
    int timeout;
    int has_success;
    int prev_index;
    int fb_num;

    struct v4l2_format src_fmt;
    struct v4l2_format dst_fmt;

    struct MCStoredFrame stored;
    struct MCBuffer *fbs;
} MCBackendV4l2;

static void ScalePlaneSimple(int src_width, int src_height,
                             int dst_width, int dst_height,
                             int src_stride, int dst_stride,
                             const uint8_t *src_ptr, uint8_t *dst_ptr) {
    int i, j;
    int dx = (src_width << 16) / dst_width;
    int dy = (src_height << 16) / dst_height;
    int y = (dy >= 65536) ? ((dy >> 1) - 32768) : (dy >> 1);
    for (j = 0; j < dst_height; ++j) {
        int x = (dx >= 65536) ? ((dx >> 1) - 32768) : (dx >> 1);
        int yi = y >> 16;
        const uint8_t *src = src_ptr + yi * src_stride;
        uint8_t *dst = dst_ptr;
        for (i = 0; i < dst_width; ++i) {
            *dst++ = src[x >> 16];
            x += dx;
        }
        dst_ptr += dst_stride;
        y += dy;
    }
}

static void make_yu12_black(unsigned char *dest,
                            uint32_t width,
                            uint32_t height)
{
    uint32_t x, y;
    unsigned char *udest, *vdest;

    /* Y */
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            *dest++ = 16;
        }
    }

    /* U + V */
    udest = dest;
    vdest = dest + width * height / 4;

    for (y = 0; y < height / 2; y++) {
        for (x = 0; x < width / 2; x++) {
            *udest++ = *vdest++ = 128;
        }
    }
}

static void marucam_scale_yuv420(void *src,
                    uint32_t src_width, uint32_t src_height,
                    void *dst, uint32_t dst_width, uint32_t dst_height)
{
    uint32_t src_halfwidth = (src_width + 1) >> 1;
    uint32_t src_halfheight = (src_height + 1) >> 1;
    uint32_t dst_halfwidth = (dst_width + 1) >> 1;
    uint32_t dst_halfheight = (dst_height + 1) >> 1;

    uint8_t *src_u = src + (src_width * src_height);
    uint8_t *src_v = src_u + (src_width * src_height / 4);

    uint8_t *dst_u = dst + (dst_width * dst_height);
    uint8_t *dst_v = dst_u + (dst_width * dst_height / 4);

    ScalePlaneSimple(src_width, src_height,
                     dst_width, dst_height,
                     src_width, dst_width,
                     src, dst);
    ScalePlaneSimple(src_halfwidth, src_halfheight,
                     dst_halfwidth, dst_halfheight,
                     src_halfwidth, dst_halfwidth,
                     src_u, dst_u);
    ScalePlaneSimple(src_halfwidth, src_halfheight,
                     dst_halfwidth, dst_halfheight,
                     src_halfwidth, dst_halfwidth,
                     src_v, dst_v);
}

static int yioctl(int fd, int req, void *arg)
{
    int r;

    do {
        r = ioctl(fd, req, arg);
    } while (r < 0 && errno == EINTR);

    return r;
}

static int xioctl(int fd, int req, void *arg)
{
    int r;

    do {
        r = v4l2_ioctl(fd, req, arg);
    } while (r < 0 && errno == EINTR);

    return r;
}

static void backend_v4l2_reset_controls(MCBackendV4l2 *backend)
{
    uint32_t i;
    for (i = 0; i < ARRAY_SIZE(ctrl_tbl); i++) {
        if (ctrl_tbl[i].hit) {
            struct v4l2_control ctrl = {0,};
            ctrl.id = ctrl_tbl[i].id;
            ctrl.value = ctrl_tbl[i].init_val;
            ctrl_tbl[i].hit = ctrl_tbl[i].init_val = 0;
            ctrl_tbl[i].min = ctrl_tbl[i].max = ctrl_tbl[i].step = 0;
            if (xioctl(backend->fd, VIDIOC_S_CTRL, &ctrl) < 0) {
                ERR("Failed to reset control value: id(0x%x), errstr(%s)\n",
                    ctrl.id, strerror(errno));
            }
        }
    }
    TRACE("[%s] Reset done\n", __func__);
}

static int32_t value_convert_from_guest(int32_t min, int32_t max, int32_t value)
{
    double rate = 0.0;
    int32_t dist = 0, ret = 0;

    dist = max - min;

    if (dist < MARUCAM_CTRL_VALUE_MAX) {
        rate = (double)MARUCAM_CTRL_VALUE_MAX / (double)dist;
        ret = min + (int32_t)(value / rate);
    } else {
        rate = (double)dist / (double)MARUCAM_CTRL_VALUE_MAX;
        ret = min + (int32_t)(rate * value);
    }
    return ret;
}

static int32_t value_convert_to_guest(int32_t min, int32_t max, int32_t value)
{
    double rate  = 0.0;
    int32_t dist = 0, ret = 0;

    dist = max - min;

    if (dist < MARUCAM_CTRL_VALUE_MAX) {
        rate = (double)MARUCAM_CTRL_VALUE_MAX / (double)dist;
        ret = (int32_t)((double)(value - min) * rate);
    } else {
        rate = (double)dist / (double)MARUCAM_CTRL_VALUE_MAX;
        ret = (int32_t)((double)(value - min) / rate);
    }

    return ret;
}

static void set_maxframeinterval(int fd, uint32_t pixel_format,
                        uint32_t width, uint32_t height)
{
    struct v4l2_frmivalenum fival;
    struct v4l2_streamparm sp;
    uint32_t min_num = 0, min_denom = 0;

    CLEAR(fival);
    fival.pixel_format = pixel_format;
    fival.width = width;
    fival.height = height;

    if (xioctl(fd, VIDIOC_ENUM_FRAMEINTERVALS, &fival) < 0) {
        ERR("Unable to enumerate intervals for pixelformat(0x%x), (%d:%d)\n",
            pixel_format, width, height);
        return;
    }

    if (fival.type == V4L2_FRMIVAL_TYPE_DISCRETE) {
        float max_ival = -1.0;
        do {
            float cur_ival = (float)fival.discrete.numerator
                        / (float)fival.discrete.denominator;
            if (cur_ival > max_ival) {
                max_ival = cur_ival;
                min_num = fival.discrete.numerator;
                min_denom = fival.discrete.denominator;
            }
            TRACE("Discrete frame interval %u/%u supported\n",
                 fival.discrete.numerator, fival.discrete.denominator);
            fival.index++;
        } while (xioctl(fd, VIDIOC_ENUM_FRAMEINTERVALS, &fival) >= 0);
    } else if ((fival.type == V4L2_FRMIVAL_TYPE_STEPWISE) ||
                (fival.type == V4L2_FRMIVAL_TYPE_CONTINUOUS)) {
        TRACE("Frame intervals from %u/%u to %u/%u supported",
            fival.stepwise.min.numerator, fival.stepwise.min.denominator,
            fival.stepwise.max.numerator, fival.stepwise.max.denominator);
        if (fival.type == V4L2_FRMIVAL_TYPE_STEPWISE) {
            TRACE("with %u/%u step", fival.stepwise.step.numerator,
                  fival.stepwise.step.denominator);
        }
        if (((float)fival.stepwise.max.denominator /
             (float)fival.stepwise.max.numerator) >
            ((float)fival.stepwise.min.denominator /
             (float)fival.stepwise.min.numerator)) {
            min_num = fival.stepwise.max.numerator;
            min_denom = fival.stepwise.max.denominator;
        } else {
            min_num = fival.stepwise.min.numerator;
            min_denom = fival.stepwise.min.denominator;
        }
    }
    TRACE("The actual min values: %u/%u\n", min_num, min_denom);

    CLEAR(sp);
    sp.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    sp.parm.capture.timeperframe.numerator = min_num;
    sp.parm.capture.timeperframe.denominator = min_denom;

    if (xioctl(fd, VIDIOC_S_PARM, &sp) < 0) {
        ERR("Failed to set to minimum FPS(%u/%u)\n", min_num, min_denom);
    }
}

static uint32_t stop_capturing(MCBackendV4l2 *backend)
{
    enum v4l2_buf_type type;

    type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (xioctl(backend->fd, VIDIOC_STREAMOFF, &type) < 0) {
        ERR("Failed to ioctl() with VIDIOC_STREAMOFF: %s\n", strerror(errno));
        return errno;
    }
    return 0;
}

static uint32_t start_capturing(MCBackendV4l2 *backend)
{
    enum v4l2_buf_type type;

    type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (xioctl(backend->fd, VIDIOC_STREAMON, &type) < 0) {
        ERR("Failed to ioctl() with VIDIOC_STREAMON: %s\n", strerror(errno));
        return errno;
    }
    return 0;
}

static void backend_v4l2_storedframe_clear(MCBackendV4l2 *backend)
{
    if (backend->stored.data) {
        g_free(backend->stored.data);
        backend->stored.data = NULL;
    }
    memset(&backend->stored, 0x00, sizeof(struct MCStoredFrame));
}

static void backend_v4l2_storedframe_set(MCBackendV4l2 *backend)
{
    backend->stored.width = backend->dst_fmt.fmt.pix.width;
    backend->stored.height = backend->dst_fmt.fmt.pix.height;
    backend->stored.pixelformat = backend->dst_fmt.fmt.pix.pixelformat;
    backend->stored.size = backend->dst_fmt.fmt.pix.sizeimage;
    if (backend->stored.data) {
        g_free(backend->stored.data);
        backend->stored.data = NULL;
    }
    backend->stored.data = (void *)g_malloc0(backend->stored.size);
    memcpy(backend->stored.data,
           backend->fbs[backend->prev_index].data,
           backend->stored.size);
    TRACE("Saves a frame data\n");
}

static void free_framebuffers(MCBackendV4l2 *backend)
{
    int i;

    if (backend->fbs == NULL) {
        ERR("The framebuffer is NULL. Failed to release the framebuffer\n");
        return;
    } else if (backend->fb_num == 0) {
        ERR("The buffer count is 0. Failed to release the framebuffer\n");
        return;
    } else {
        TRACE("[%s]: fbs(0x%p), buf_num(%d)\n",
              __func__, backend->fbs, backend->fb_num);
    }

    /* Unmap framebuffers. */
    for (i = 0; i < backend->fb_num; i++) {
        if (backend->fbs[i].data != NULL) {
            v4l2_munmap(backend->fbs[i].data, backend->fbs[i].size);
            backend->fbs[i].data = NULL;
            backend->fbs[i].size = 0;
        } else {
            ERR("framebuffer[%d].data is NULL.\n", i);
        }
    }
    backend->prev_index = -1;
    g_free(backend->fbs);
    backend->fbs = NULL;
    backend->fb_num = 0;
}

static uint32_t
mmap_framebuffers(MCBackendV4l2 *backend)
{
    struct v4l2_requestbuffers req;
    MCBuffer **fb = &backend->fbs;
    int *buf_num = &backend->fb_num;

    CLEAR(req);
    req.count   = MARUCAM_DEFAULT_BUFFER_COUNT;
    req.type    = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory  = V4L2_MEMORY_MMAP;
    if (xioctl(backend->fd, VIDIOC_REQBUFS, &req) < 0) {
        if (errno == EINVAL) {
            ERR("%s does not support memory mapping: %s\n",
                backend->dev_name, strerror(errno));
        } else {
            ERR("Failed to request bufs: %s\n", strerror(errno));
        }
        return errno;
    }
    if (req.count == 0) {
        ERR("Insufficient buffer memory on %s\n", backend->dev_name);
        return EINVAL;
    }

    *fb = g_new0(MCBuffer, req.count);
    if (*fb == NULL) {
        ERR("Not enough memory to allocate framebuffers\n");
        return ENOMEM;
    }

    for (*buf_num = 0; *buf_num < req.count; ++*buf_num) {
        struct v4l2_buffer buf;
        CLEAR(buf);
        buf.type    = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory  = V4L2_MEMORY_MMAP;
        buf.index   = *buf_num;
        if (xioctl(backend->fd, VIDIOC_QUERYBUF, &buf) < 0) {
            ERR("Failed to ioctl() with VIDIOC_QUERYBUF: %s\n",
                strerror(errno));
            return errno;
        }

        (*fb)[*buf_num].size = buf.length;
        (*fb)[*buf_num].data = v4l2_mmap(NULL,
                     buf.length,
                     PROT_READ | PROT_WRITE,
                     MAP_SHARED,
                     backend->fd, buf.m.offset);
        if (MAP_FAILED == (*fb)[*buf_num].data) {
            ERR("Failed to mmap: %s\n", strerror(errno));
            return errno;
        }

        /* Queue the mapped buffer. */
        CLEAR(buf);
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = *buf_num;
        if (xioctl(backend->fd, VIDIOC_QBUF, &buf) < 0) {
            ERR("Failed to ioctl() with VIDIOC_QBUF: %s\n", strerror(errno));
            return errno;
        }
    }
    return 0;
}

static int is_streamon(MaruCamState *state)
{
    int st;
    qemu_mutex_lock(&state->thread_mutex);
    st = state->streamon;
    qemu_mutex_unlock(&state->thread_mutex);
    return (st == _MC_THREAD_STREAMON);
}

static int is_stream_paused(MaruCamState *state)
{
    int st;
    qemu_mutex_lock(&state->thread_mutex);
    st = state->streamon;
    qemu_mutex_unlock(&state->thread_mutex);
    return (st == _MC_THREAD_PAUSED);
}

/* sends a frame, YU12/black color  */
/* TODO: add other pixel format method */
static void __raise_dummy_intr(MaruCamState *state)
{
    void *buf = NULL;
    MCBackendV4l2 *backend = (MCBackendV4l2 *)(state->backend);

    qemu_mutex_lock(&state->thread_mutex);
    if (state->streamon == _MC_THREAD_STREAMON && state->req_frame) {
        buf = state->fb_ptr + state->buf_size * (state->req_frame - 1);
        if (backend->stored.data) {
            if (backend->stored.width == backend->dst_fmt.fmt.pix.width &&
                backend->stored.height == backend->dst_fmt.fmt.pix.height) {
                TRACE("Copies the previuos frame\n");
                memcpy(buf, backend->stored.data, state->buf_size);
            } else {
                TRACE("Resizes the previous frame\n");
                marucam_scale_yuv420(backend->stored.data,
                                     backend->stored.width,
                                     backend->stored.height,
                                     buf,
                                     backend->dst_fmt.fmt.pix.width,
                                     backend->dst_fmt.fmt.pix.height);
            }
        } else {
            TRACE("Sends a black frame\n");
            make_yu12_black(buf,
                            backend->dst_fmt.fmt.pix.width,
                            backend->dst_fmt.fmt.pix.height);
        }
        state->req_frame = 0; /* clear request */
        state->isr |= 0x01;   /* set a flag of raising a interrupt */
        qemu_bh_schedule(state->tx_bh);
    }
    qemu_mutex_unlock(&state->thread_mutex);
}

static void __raise_err_intr(MaruCamState *state)
{
    qemu_mutex_lock(&state->thread_mutex);
    if (state->streamon == _MC_THREAD_STREAMON) {
        state->req_frame = 0; /* clear request */
        state->isr = 0x08;   /* set a error flag of raising a interrupt */
        qemu_bh_schedule(state->tx_bh);
    }
    qemu_mutex_unlock(&state->thread_mutex);
}

static void
notify_buffer_ready(MaruCamState *state, uint32_t buf_index)
{
    void *buf = NULL;
    MCBackendV4l2 *backend = (MCBackendV4l2 *)(state->backend);

    qemu_mutex_lock(&state->thread_mutex);
    if (state->streamon == _MC_THREAD_STREAMON) {
        if (backend->ready_count < MARUCAM_SKIPFRAMES) {
            /* skip a frame cause first some frame are distorted */
            ++backend->ready_count;
            TRACE("Skip %d frame\n", backend->ready_count);
            qemu_mutex_unlock(&state->thread_mutex);
            return;
        }
        if (state->req_frame == 0) {
            qemu_mutex_unlock(&state->thread_mutex);
            return;
        }
        buf = state->fb_ptr + state->buf_size * (state->req_frame - 1);
        memcpy(buf, backend->fbs[buf_index].data, state->buf_size);
        backend->prev_index = buf_index;
        backend->has_success = 1;
        state->req_frame = 0; /* clear request */
        state->isr |= 0x01;   /* set a flag of rasing a interrupt */
        qemu_bh_schedule(state->tx_bh);
    }
    qemu_mutex_unlock(&state->thread_mutex);
}

static int read_frame(MaruCamState *state)
{
    struct v4l2_buffer buf;
    MCBackendV4l2 *backend = (MCBackendV4l2 *)(state->backend);

    CLEAR(buf);
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;
    if (xioctl(backend->fd, VIDIOC_DQBUF, &buf) < 0) {
        switch (errno) {
        case EAGAIN:
        case EINTR:
            ERR("DQBUF error, try again: %s\n", strerror(errno));
            return 0;
        case EIO:
            ERR("The v4l2_read() met the EIO\n");
            if (backend->convert_trial-- == -1) {
                ERR("Try count for v4l2_read is exceeded: %s\n",
                    strerror(errno));
                return -1;
            }
            return 0;
        default:
            ERR("DQBUF error: %s\n", strerror(errno));
            return -1;
        }
    }

    notify_buffer_ready(state, buf.index);

    if (xioctl(backend->fd, VIDIOC_QBUF, &buf) < 0) {
        ERR("QBUF error: %s\n", strerror(errno));
        return -1;
    }
    return 0;
}

static int __v4l2_streaming(MaruCamState *state)
{
    fd_set fds;
    struct timeval tv;
    int ret;
    MCBackendV4l2 *backend = (MCBackendV4l2 *)(state->backend);

    FD_ZERO(&fds);
    FD_SET(backend->fd, &fds);

    tv.tv_sec = 1;
    tv.tv_usec = 0;

    ret = select(backend->fd + 1, &fds, NULL, NULL, &tv);
    if (ret < 0) {
        if (errno == EAGAIN || errno == EINTR) {
            ERR("Select again: %s\n", strerror(errno));
            return 0;
        }
        ERR("Failed to select: %s\n", strerror(errno));
        __raise_err_intr(state);
        return -1;
    } else if (!ret) {
        backend->timeout++;
        ERR("Select timed out: count(%u)\n", backend->timeout);
        if (backend->ready_count <= MARUCAM_SKIPFRAMES) {
            switch (backend->timeout) {
            case 1:
                ERR("Waiting for reading a frame data\n");
                return 0;
            case 2:
            case 3:
            case 4:
                ERR("Sends dummy data to initialize the camera\n");
                __raise_dummy_intr(state);
                return 0;
            default:
                ERR("Webcam is busy, failed to a read frame."
                    " Raises an error\n");
                __raise_err_intr(state);
                return -1;
            }
        }
        if (backend->timeout >= 5) {
            ERR("Webcam is busy, failed to a read frame. Raises an error\n");
            __raise_err_intr(state);
            return -1;
        }
        if (backend->prev_index != -1) {
            ERR("Sends previous frame data\n");
            notify_buffer_ready(state, backend->prev_index);
        }
        return 0;
    }

    if (backend->fd < 0) {
        ERR("The file descriptor is closed or not opened\n");
        __raise_err_intr(state);
        return -1;
    }

    ret = read_frame(state);
    if (ret < 0) {
        ERR("Failed to operate the read_frame()\n");
        __raise_err_intr(state);
        return -1;
    }

    /* clear the skip count for select time-out */
    if (backend->timeout > 0) {
        backend->timeout = 0;
    }

    return 0;
}

/* Worker thread */
static void *marucam_worker_thread(void *thread_param)
{
    MaruCamState *state = (MaruCamState *)thread_param;
    MCBackendV4l2 *backend = (MCBackendV4l2 *)(state->backend);

    while (1) {
        qemu_mutex_lock(&state->thread_mutex);
        state->streamon = _MC_THREAD_PAUSED;
        qemu_cond_wait(&state->thread_cond, &state->thread_mutex);
        qemu_mutex_unlock(&state->thread_mutex);

        if (state->destroying) {
            break;
        }

        backend->convert_trial = 10;
        backend->ready_count = 0;
        backend->timeout = 0;
        backend->has_success = 0;
        qemu_mutex_lock(&state->thread_mutex);
        state->streamon = _MC_THREAD_STREAMON;
        qemu_mutex_unlock(&state->thread_mutex);
        INFO("Streaming on ......\n");

        while (1) {
            if (is_streamon(state)) {
                if (__v4l2_streaming(state) < 0) {
                    INFO("...... Streaming off\n");
                    break;
                }
            } else {
                INFO("...... Streaming off\n");
                break;
            }
        }
    }

    return NULL;
}

int marucam_device_check(void)
{
    int tmp_fd;
    struct timeval t1, t2;
    struct stat st;
    struct v4l2_fmtdesc format;
    struct v4l2_frmsizeenum size;
    struct v4l2_capability cap;
    int ret = 0;
    const char *dev_name = "/dev/video0";

    gettimeofday(&t1, NULL);
    if (stat(dev_name, &st) < 0) {
        INFO("<WARNING> Cannot identify '%s': %s\n", dev_name, strerror(errno));
    } else {
        if (!S_ISCHR(st.st_mode)) {
            INFO("<WARNING>%s is no character device\n", dev_name);
        }
    }

    tmp_fd = open(dev_name, O_RDWR | O_NONBLOCK, 0);
    if (tmp_fd < 0) {
        INFO("Camera device open failed: %s\n", dev_name);
        gettimeofday(&t2, NULL);
        INFO("Elapsed time: %lu:%06lu\n",
            t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);
        return ret;
    }
    if (ioctl(tmp_fd, VIDIOC_QUERYCAP, &cap) < 0) {
        INFO("Could not qeury video capabilities\n");
        close(tmp_fd);
        gettimeofday(&t2, NULL);
        INFO("Elapsed time: %lu:%06lu\n",
            t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);
        return ret;
    }
    if (!(cap.capabilities & V4L2_CAP_VIDEO_CAPTURE) ||
            !(cap.capabilities & V4L2_CAP_STREAMING)) {
        INFO("Not supported video driver\n");
        close(tmp_fd);
        gettimeofday(&t2, NULL);
        INFO("Elapsed time: %lu:%06lu\n",
            t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);
        return ret;
    }
    ret = 1;

    INFO("Driver: %s\n", cap.driver);
    INFO("Card:  %s\n", cap.card);
    INFO("Bus info: %s\n", cap.bus_info);

    CLEAR(format);
    format.index = 0;
    format.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    if (yioctl(tmp_fd, VIDIOC_ENUM_FMT, &format) < 0) {
        close(tmp_fd);
        gettimeofday(&t2, NULL);
        INFO("Elapsed time: %lu:%06lu\n",
            t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);
        return ret;
    }

    do {
        CLEAR(size);
        size.index = 0;
        size.pixel_format = format.pixelformat;

        INFO("PixelFormat: %c%c%c%c\n",
             (char)(format.pixelformat),
             (char)(format.pixelformat >> 8),
             (char)(format.pixelformat >> 16),
             (char)(format.pixelformat >> 24));

        if (yioctl(tmp_fd, VIDIOC_ENUM_FRAMESIZES, &size) < 0) {
            close(tmp_fd);
            gettimeofday(&t2, NULL);
            INFO("Elapsed time: %lu:%06lu\n",
                t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);
            return ret;
        }

        if (size.type == V4L2_FRMSIZE_TYPE_DISCRETE) {
            do {
                INFO("\tGot a discrete frame size %dx%d\n",
                     size.discrete.width, size.discrete.height);
                     size.index++;
            } while (yioctl(tmp_fd, VIDIOC_ENUM_FRAMESIZES, &size) >= 0);
        } else if (size.type == V4L2_FRMSIZE_TYPE_STEPWISE) {
            INFO("We have stepwise frame sizes:\n");
            INFO("\tmin width: %d, min height: %d\n",
                 size.stepwise.min_width, size.stepwise.min_height);
            INFO("\tmax width: %d, max height: %d\n",
                 size.stepwise.max_width, size.stepwise.max_height);
            INFO("\tstep width: %d, step height: %d\n",
                 size.stepwise.step_width, size.stepwise.step_height);
        } else if (size.type == V4L2_FRMSIZE_TYPE_CONTINUOUS) {
            INFO("We have continuous frame sizes:\n");
            INFO("\tmin width: %d, min height: %d\n",
                 size.stepwise.min_width, size.stepwise.min_height);
            INFO("\tmax width: %d, max height: %d\n",
                 size.stepwise.max_width, size.stepwise.max_height);

        }
        format.index++;
    } while (yioctl(tmp_fd, VIDIOC_ENUM_FMT, &format) >= 0);

    close(tmp_fd);
    gettimeofday(&t2, NULL);
    INFO("Elapsed time: %lu:%06lu\n",
         t2.tv_sec-t1.tv_sec, t2.tv_usec-t1.tv_usec);
    return ret;
}

static void backend_v4l2_init(MaruCamState *state)
{
    state->destroying = false;
    qemu_thread_create(&state->thread_id,
                       MARUCAM_THREAD_NAME,
                       marucam_worker_thread,
                       (void *)state,
                       QEMU_THREAD_JOINABLE);
    state->initialized = true;
}

static void backend_v4l2_reset(MaruCamState *state)
{
    state->backend->close(state);
}

static void backend_v4l2_release(MaruCamState *state)
{
    MCBackendV4l2 *backend = (MCBackendV4l2 *)(state->backend);

    state->destroying = true;
    qemu_mutex_lock(&state->thread_mutex);
    qemu_cond_signal(&state->thread_cond);
    qemu_mutex_unlock(&state->thread_mutex);
    qemu_thread_join(&state->thread_id);
    g_free(backend);
    backend = NULL;
}

static void backend_v4l2_open(MaruCamState *state)
{
    MCBackendV4l2 *backend = (MCBackendV4l2 *)(state->backend);

    if (backend->dev_name[0] == '\0') {
        const char *dev_name = "/dev/video0";
        pstrcpy(backend->dev_name, sizeof(backend->dev_name), dev_name);
    }

    backend->fd = v4l2_open(backend->dev_name, O_RDWR | O_NONBLOCK, 0);
    if (backend->fd < 0) {
        ERR("The v4l2 device open failed: %s\n", backend->dev_name);
        state->ret_val = EINVAL;
        return;
    }
    INFO("Opened\n");

    /* FIXME : Do not use fixed values
    CLEAR(dst_fmt);
    dst_fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    dst_fmt.fmt.pix.width = 640;
    dst_fmt.fmt.pix.height = 480;
    dst_fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
    dst_fmt.fmt.pix.field = V4L2_FIELD_ANY;

    if (xioctl(v4l2_fd, VIDIOC_S_FMT, &dst_fmt) < 0) {
        ERR("Failed to set video format: format(0x%x), width:height(%d:%d), "
          "errstr(%s)\n", dst_fmt.fmt.pix.pixelformat, dst_fmt.fmt.pix.width,
          dst_fmt.fmt.pix.height, strerror(errno));
        param->errCode = errno;
        v4l2_close(v4l2_fd);
        v4l2_fd = -1;
        return;
    }
    TRACE("Set the default format: w:h(%dx%d), fmt(0x%x), size(%d), "
         "color(%d), field(%d)\n",
         dst_fmt.fmt.pix.width, dst_fmt.fmt.pix.height,
         dst_fmt.fmt.pix.pixelformat, dst_fmt.fmt.pix.sizeimage,
         dst_fmt.fmt.pix.colorspace, dst_fmt.fmt.pix.field);
  */
}

static void backend_v4l2_close(MaruCamState *state)
{
    MCBackendV4l2 *backend = (MCBackendV4l2 *)(state->backend);

    if (!is_stream_paused(state)) {
        state->backend->stream_off(state);
    }

    backend_v4l2_reset_controls(backend);
    backend_v4l2_storedframe_clear(backend);

    if (backend->fd >= 0) {
        v4l2_close(backend->fd);
        backend->fd = -1;
        INFO("Closed\n");
    }
}

static void backend_v4l2_stream_on(MaruCamState *state)
{
    MCBackendV4l2 *backend = (MCBackendV4l2 *)(state->backend);

    struct timespec req;
    req.tv_sec = 0;
    req.tv_nsec = 10000000;

    INFO("Pixfmt(%c%c%c%C), W:H(%d:%d), buf size(%u)\n",
         (char)(backend->dst_fmt.fmt.pix.pixelformat),
         (char)(backend->dst_fmt.fmt.pix.pixelformat >> 8),
         (char)(backend->dst_fmt.fmt.pix.pixelformat >> 16),
         (char)(backend->dst_fmt.fmt.pix.pixelformat >> 24),
         backend->dst_fmt.fmt.pix.width,
         backend->dst_fmt.fmt.pix.height,
         backend->dst_fmt.fmt.pix.sizeimage);

    state->ret_val = mmap_framebuffers(backend);
    if (state->ret_val) {
        ERR("Failed to mmap framebuffers\n");
        if (backend->fbs != NULL) {
            free_framebuffers(backend);
        }
        return;
    }

    state->ret_val = start_capturing(backend);
    if (state->ret_val) {
        if (backend->fbs != NULL) {
            free_framebuffers(backend);
        }
        return;
    }

    INFO("Starting preview\n");
    state->buf_size = backend->dst_fmt.fmt.pix.sizeimage;
    qemu_mutex_lock(&state->thread_mutex);
    qemu_cond_signal(&state->thread_cond);
    qemu_mutex_unlock(&state->thread_mutex);

    /* nanosleep until thread is streamon  */
    while (!is_streamon(state)) {
        nanosleep(&req, NULL);
    }
}

static void backend_v4l2_stream_off(MaruCamState *state)
{
    struct timespec req;
    struct v4l2_requestbuffers reqbuf;
    req.tv_sec = 0;
    req.tv_nsec = 50000000;
    MCBackendV4l2 *backend = (MCBackendV4l2 *)(state->backend);

    if (is_streamon(state)) {
        qemu_mutex_lock(&state->thread_mutex);
        state->streamon = _MC_THREAD_STREAMOFF;
        qemu_mutex_unlock(&state->thread_mutex);

        /* nanosleep until thread is paused  */
        while (!is_stream_paused(state)) {
            nanosleep(&req, NULL);
        }
    }

    if (backend->has_success) {
        backend_v4l2_storedframe_set(backend);
    }

    state->ret_val = stop_capturing(backend);
    if (state->ret_val) {
        ERR("Try again to turn off streaming\n");
        state->ret_val = stop_capturing(backend);
    }
    if (backend->fbs != NULL) {
        free_framebuffers(backend);
    }
    state->buf_size = 0;

    reqbuf.count = 0;
    reqbuf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    reqbuf.memory = V4L2_MEMORY_MMAP;
    if (xioctl(backend->fd, VIDIOC_REQBUFS, &reqbuf) < 0) {
        ERR("Failed to ioctl() with VIDIOC_REQBUF in stop_preview: %s\n",
            strerror(errno));
    }

    INFO("Stopping preview\n");
}


static void backend_v4l2_s_parm(MaruCamState *state)
{
    MCBackendV4l2 *backend = (MCBackendV4l2 *)(state->backend);

    /* If KVM enabled, We use default FPS of the webcam.
     * If KVM disabled, we use mininum FPS of the webcam */
    if (!kvm_enabled()) {
        set_maxframeinterval(backend->fd,
                             backend->dst_fmt.fmt.pix.pixelformat,
                             backend->dst_fmt.fmt.pix.width,
                             backend->dst_fmt.fmt.pix.height);
    }
}

static void backend_v4l2_g_parm(MaruCamState *state)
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

static void backend_v4l2_s_fmt(MaruCamState *state)
{
    struct v4l2_format fmt;
    MCBackendV4l2 *backend = (MCBackendV4l2 *)(state->backend);
    struct v4l2_pix_format *f = (struct v4l2_pix_format *)state->io_ptr;

    CLEAR(fmt);
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    memcpy(&(fmt.fmt.pix), f, sizeof(struct v4l2_pix_format));

    if (xioctl(backend->fd, VIDIOC_S_FMT, &fmt) < 0) {
        ERR("Failed to set video format: format(0x%x), w:h(%d:%d), "
          "errstr(%s)\n", fmt.fmt.pix.pixelformat, fmt.fmt.pix.width,
          fmt.fmt.pix.height, strerror(errno));
        state->ret_val = errno;
        return;
    }
    memcpy(f, &(fmt.fmt.pix), sizeof(struct v4l2_pix_format));
    memcpy(&backend->dst_fmt, &fmt, sizeof(struct v4l2_format));

    TRACE("Set the format: w:h(%dx%d), fmt(0x%x), "
          "bytesperline(%d), sizeimage(%d), colorspace(%d)\n",
          fmt.fmt.pix.width, fmt.fmt.pix.height,
          fmt.fmt.pix.pixelformat, fmt.fmt.pix.bytesperline,
          fmt.fmt.pix.sizeimage, fmt.fmt.pix.colorspace);
}

static void backend_v4l2_g_fmt(MaruCamState *state)
{
    struct v4l2_format fmt;
    MCBackendV4l2 *backend = (MCBackendV4l2 *)(state->backend);
    struct v4l2_pix_format *f = (struct v4l2_pix_format *)state->io_ptr;

    CLEAR(fmt);
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    memcpy(&(fmt.fmt.pix), f, sizeof(struct v4l2_pix_format));

    if (xioctl(backend->fd, VIDIOC_G_FMT, &fmt) < 0) {
        ERR("Failed to get video format: %s\n", strerror(errno));
        state->ret_val = errno;
        return;
    }
    memcpy(f, &(fmt.fmt.pix), sizeof(struct v4l2_pix_format));

    TRACE("Get the format: w:h(%dx%d), fmt(0x%x), "
          "bytesperline(%d), sizeimage(%d), colorspace(%d)\n",
          fmt.fmt.pix.width, fmt.fmt.pix.height,
          fmt.fmt.pix.pixelformat, fmt.fmt.pix.bytesperline,
          fmt.fmt.pix.sizeimage, fmt.fmt.pix.colorspace);
}

static void backend_v4l2_try_fmt(MaruCamState *state)
{
    struct v4l2_format fmt;
    MCBackendV4l2 *backend = (MCBackendV4l2 *)(state->backend);
    struct v4l2_pix_format *f = (struct v4l2_pix_format *)state->io_ptr;

    CLEAR(fmt);
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    memcpy(&(fmt.fmt.pix), f, sizeof(struct v4l2_pix_format));

    if (xioctl(backend->fd, VIDIOC_TRY_FMT, &fmt) < 0) {
        ERR("Failed to check video format: format(0x%x), w:h(%d:%d),"
            " errstr(%s)\n", fmt.fmt.pix.pixelformat, fmt.fmt.pix.width,
            fmt.fmt.pix.height, strerror(errno));
        state->ret_val = errno;
        return;
    }
    memcpy(f, &(fmt.fmt.pix), sizeof(struct v4l2_pix_format));

    TRACE("Check the format: w:h(%dx%d), pix_fmt(0x%x), "
          "bytesperline(%d), sizeimage(%d), colorspace(%d)\n",
          fmt.fmt.pix.width, fmt.fmt.pix.height,
          fmt.fmt.pix.pixelformat, fmt.fmt.pix.bytesperline,
          fmt.fmt.pix.sizeimage, fmt.fmt.pix.colorspace);
}

static void backend_v4l2_enum_fmt(MaruCamState *state)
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

static void backend_v4l2_query_ctrl(MaruCamState *state)
{
    uint32_t i;
    MCBackendV4l2 *backend = (MCBackendV4l2 *)(state->backend);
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

    if (xioctl(backend->fd, VIDIOC_QUERYCTRL, qc) < 0) {
        if (errno != EINVAL) {
            ERR("Failed to query video controls: %s\n", strerror(errno));
        }
        state->ret_val = errno;
        return;
    } else {
        struct v4l2_control sctrl, gctrl;
        CLEAR(sctrl);
        CLEAR(gctrl);
        sctrl.id = gctrl.id = qc->id;
        if (xioctl(backend->fd, VIDIOC_G_CTRL, &gctrl) < 0) {
            ERR("[%s] Failed to get video control value: id(0x%x), "
                "errstr(%s)\n",
                __func__, gctrl.id, strerror(errno));
            state->ret_val = errno;
            return;
        }

        ctrl_tbl[i].hit = 1;
        ctrl_tbl[i].min = qc->minimum;
        ctrl_tbl[i].max = qc->maximum;
        ctrl_tbl[i].step = qc->step;
        ctrl_tbl[i].init_val = gctrl.value;

        if ((qc->maximum + qc->minimum) == 0) {
            sctrl.value = 0;
        } else {
            sctrl.value = (qc->maximum + qc->minimum) / 2;
        }

        if (xioctl(backend->fd, VIDIOC_S_CTRL, &sctrl) < 0) {
            ERR("[%s] Failed to set control value: id(0x%x), value(%d), "
                "errstr(%s)\n",
                __func__, sctrl.id, sctrl.value, strerror(errno));
            state->ret_val = errno;
            return;
        }

        INFO("Query Control: id(0x%x), name(%s), min(%d), max(%d), step(%d), "
             "def_value(%d), flags(0x%x), get_value(%d), set_value(%d)\n",
             qc->id, qc->name, qc->minimum, qc->maximum,
             qc->step, qc->default_value, qc->flags,
             gctrl.value, sctrl.value);
    }

    /* set fixed values by FW configuration file */
    qc->minimum = MARUCAM_CTRL_VALUE_MIN;    /* minimum */
    qc->maximum = MARUCAM_CTRL_VALUE_MAX;    /* maximum */
    qc->step = MARUCAM_CTRL_VALUE_STEP;   /* step */
    qc->default_value = MARUCAM_CTRL_VALUE_MID;    /* default_value */
}

static void backend_v4l2_s_ctrl(MaruCamState *state)
{
    uint32_t i;
    struct v4l2_control *ctrl = (struct v4l2_control *)state->io_ptr;
    MCBackendV4l2 *backend = (MCBackendV4l2 *)(state->backend);

    switch (ctrl->id) {
    case V4L2_CID_BRIGHTNESS:
        i = 0;
        TRACE("%d is set to the value of the BRIGHTNESS\n", ctrl->value);
        break;
    case V4L2_CID_CONTRAST:
        i = 1;
        TRACE("%d is set to the value of the CONTRAST\n", ctrl->value);
        break;
    case V4L2_CID_SATURATION:
        i = 2;
        TRACE("%d is set to the value of the SATURATION\n", ctrl->value);
        break;
    case V4L2_CID_SHARPNESS:
        i = 3;
        TRACE("%d is set to the value of the SHARPNESS\n", ctrl->value);
        break;
    default:
        ERR("Our emulator does not support this control: 0x%x\n", ctrl->id);
        state->ret_val = EINVAL;
        return;
    }

    ctrl->value = value_convert_from_guest(ctrl_tbl[i].min,
            ctrl_tbl[i].max, ctrl->value);
    if (xioctl(backend->fd, VIDIOC_S_CTRL, ctrl) < 0) {
        ERR("Failed to set control value: id(0x%x), value(%d), errstr(%s)\n",
            ctrl->id, ctrl->value, strerror(errno));
        state->ret_val = errno;
        return;
    }
}

static void backend_v4l2_g_ctrl(MaruCamState *state)
{
    uint32_t i;
    struct v4l2_control *ctrl = (struct v4l2_control *)state->io_ptr;
    MCBackendV4l2 *backend = (MCBackendV4l2 *)(state->backend);

    switch (ctrl->id) {
    case V4L2_CID_BRIGHTNESS:
        TRACE("Gets the value of the BRIGHTNESS\n");
        i = 0;
        break;
    case V4L2_CID_CONTRAST:
        TRACE("Gets the value of the CONTRAST\n");
        i = 1;
        break;
    case V4L2_CID_SATURATION:
        TRACE("Gets the value of the SATURATION\n");
        i = 2;
        break;
    case V4L2_CID_SHARPNESS:
        TRACE("Gets the value of the SHARPNESS\n");
        i = 3;
        break;
    default:
        ERR("Our emulator does not support this control: 0x%x\n", ctrl->id);
        state->ret_val = EINVAL;
        return;
    }

    if (xioctl(backend->fd, VIDIOC_G_CTRL, ctrl) < 0) {
        ERR("Failed to get video control value: %s\n", strerror(errno));
        state->ret_val = errno;
        return;
    }
    ctrl->value = value_convert_to_guest(ctrl_tbl[i].min,
            ctrl_tbl[i].max, ctrl->value);
    TRACE("Value: %d\n", ctrl->value);
}

static void backend_v4l2_enum_fsizes(MaruCamState *state)
{
    struct v4l2_frmsizeenum *fsize =
                                (struct v4l2_frmsizeenum *)state->io_ptr;
    uint32_t i;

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

static void backend_v4l2_enum_fintv(MaruCamState *state)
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
    MCBackendV4l2 *backend_v4l2;

    backend_v4l2 = g_new0(MCBackendV4l2, 1);
    if (backend_v4l2 == NULL) {
        ERR("Failed to allocate memory for the native backend\n");
        return NULL;
    }

    backend_v4l2->base.state               = state;
    backend_v4l2->base.init                = backend_v4l2_init;
    backend_v4l2->base.reset               = backend_v4l2_reset;
    backend_v4l2->base.release             = backend_v4l2_release;
    backend_v4l2->base.open                = backend_v4l2_open;
    backend_v4l2->base.close               = backend_v4l2_close;
    backend_v4l2->base.stream_on           = backend_v4l2_stream_on;
    backend_v4l2->base.stream_off          = backend_v4l2_stream_off;
    backend_v4l2->base.enum_fmt            = backend_v4l2_enum_fmt;
    backend_v4l2->base.try_fmt             = backend_v4l2_try_fmt;
    backend_v4l2->base.s_fmt               = backend_v4l2_s_fmt;
    backend_v4l2->base.g_fmt               = backend_v4l2_g_fmt;
    backend_v4l2->base.s_parm              = backend_v4l2_s_parm;
    backend_v4l2->base.g_parm              = backend_v4l2_g_parm;
    backend_v4l2->base.query_ctrl          = backend_v4l2_query_ctrl;
    backend_v4l2->base.s_ctrl              = backend_v4l2_s_ctrl;
    backend_v4l2->base.g_ctrl              = backend_v4l2_g_ctrl;
    backend_v4l2->base.enum_framesizes     = backend_v4l2_enum_fsizes;
    backend_v4l2->base.enum_frameintervals = backend_v4l2_enum_fintv;

    /* set default values */
    backend_v4l2->fd = -1;

    return &backend_v4l2->base;
}
