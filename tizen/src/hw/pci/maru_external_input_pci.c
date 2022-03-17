/*
 * Common implementation of MARU Virtual External Input device by PCI bus.
 *
 * Copyright (c) 2014 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 * GunSoo Kim <gunsoo83.kim@samsung.com>
 * HyunJin Lee <hyunjin816.lee@samsung.com>
 * SangHo Park <sangho1206.park@samsung.com>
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
#include <stdarg.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include <signal.h>

#include "qemu/osdep.h"
#include "qemu-common.h"
#include "qemu/main-loop.h"
#include "qemu/error-report.h"
#include "exec/cpu-common.h"

#include "hw/qdev-properties.h"
#include "hw/maru_device_ids.h"
#include "util/new_debug_ch.h"

#include "qemu/config-file.h"
#include "maru_external_input_pci.h"
#include "hw/vigs/winsys.h"
#include "hw/vigs/work_queue.h"

DECLARE_DEBUG_CHANNEL(ext_input);
#define MARU_EXTINPUT_THREAD_NAME    "maru_extinput_worker_thread"

struct maru_extinput_saved_frame {
    void *data;
    uint32_t pixelformat;
    uint32_t width;
    uint32_t height;
    uint32_t size;
};

MaruExtInputState *extinput_state;
uint32_t onoff_state;


static void *rgb_data = NULL;
static int  rgb_ref = 0;

static struct ext_resolution dst_res[MAX_TYPE] =
{
    {ATV_WIDTH, ATV_HEIGHT, "COMPOSITE"}, /* AV */
    {ATV_WIDTH, ATV_HEIGHT, "ATV"}, /* ATV */
    {FULLHD_WIDTH, FULLHD_HEIGHT, "COMPONENT"}, /* COMPONENT */
    {FULLHD_WIDTH, FULLHD_HEIGHT, "SCART"},  /* SCART */
    {FULLHD_WIDTH, FULLHD_HEIGHT, "HDMI"},   /* HDMI */
};

static int composite_input = 0;
static int hdmi_input = 0;
static int atv_lock = 0;

static struct work_queue *g_render_queue = NULL;

/*
 * Must only be accessed from 'g_render_queue'.
 */
static struct winsys_interface *g_wsi = NULL;
static struct winsys_surface *g_ws_surface = NULL;

struct maru_extinput_set_output_work_item
{
    struct work_queue_item base;

    uint32_t sfc_id;
};

struct maru_extinput_render_work_item
{
    struct work_queue_item base;

    void *data;
    int width;
    int height;
};

static void load_yuv_image(void* fb, enum input_type input, char *path);
static void* maru_extinput_alloc_rgb(int size, enum input_type input, char *path)
{
    assert(atomic_read(&rgb_ref) == 0);
    //TODO alloc size is fixed to 1920X1080 now, but eventually it should be same as surface size. so alloc & load should be defered right after getting the surface

    rgb_data = (void *)g_malloc0(size);
    load_yuv_image(rgb_data, input, path);
    atomic_set(&rgb_ref, 1);
    return rgb_data;
}

static void* maru_extinput_get_rgb(void)
{
    if(atomic_read(&rgb_ref) == 0)
        return NULL;
    atomic_inc(&rgb_ref);
    return rgb_data;
}

static int maru_extinput_get_ref(void)
{
    return atomic_read(&rgb_ref);
}

static void maru_extinput_release_rgb(void)
{
    assert(atomic_read(&rgb_ref) > 0);

    atomic_dec(&rgb_ref);
    if (atomic_read(&rgb_ref))
        return ;
    g_free(rgb_data);
    rgb_data = NULL;
}

static void maru_extinput_set_output_work(struct work_queue_item *wq_item)
{
    struct maru_extinput_set_output_work_item *item = (struct maru_extinput_set_output_work_item*)wq_item;

    if (g_ws_surface) {
        g_ws_surface->release(g_ws_surface);
        g_ws_surface = NULL;
    }

    if (item->sfc_id) {
        g_ws_surface = g_wsi->acquire_surface(g_wsi, item->sfc_id);
    }
    g_free(item);
}

static void maru_extinput_render_work(struct work_queue_item *wq_item)
{
    struct maru_extinput_render_work_item *item = (struct maru_extinput_render_work_item*)wq_item;

    if (g_ws_surface) {
        //assert(g_ws_surface->width == item->width);
        //assert(g_ws_surface->height == item->height);
        //assert(item->data == rgb_data);
        g_ws_surface->draw_pixels(g_ws_surface, item->data);
    }
    g_free(item);
    maru_extinput_release_rgb();
}

static void maru_extinput_set_output(uint32_t sfc_id)
{
    struct maru_extinput_set_output_work_item *item;

    item = g_malloc0(sizeof(*item));

    work_queue_item_init(&item->base, &maru_extinput_set_output_work);

    item->sfc_id = sfc_id;

    work_queue_add_item(g_render_queue, &item->base);
}

static void maru_extinput_render(void *data, uint32_t width, uint32_t height)
{
    struct maru_extinput_render_work_item *item;

    item = g_malloc0(sizeof(*item));

    work_queue_item_init(&item->base, &maru_extinput_render_work);

    item->data = maru_extinput_get_rgb();
    item->width = width;
    item->height = height;

    assert(item->data != NULL);
    work_queue_add_item(g_render_queue, &item->base);
}

typedef struct tagMaruExtInputConvertFrameInfo {
    uint32_t width;
    uint32_t height;
} MaruExtInputConvertFrameInfo;

static MaruExtInputConvertFrameInfo supported_dst_frames[] = {
        { 640, 480 },
        { 1920, 1080 },
};

static int is_streamon(MaruExtInputState *state)
{
    int st;
    qemu_mutex_lock(&state->thread_mutex);
    st = state->streamon;
    qemu_mutex_unlock(&state->thread_mutex);
    return (st == _MC_THREAD_STREAMON);
}

static int is_stream_paused(MaruExtInputState *state)
{
    int st;
    qemu_mutex_lock(&state->thread_mutex);
    st = state->streamon;
    qemu_mutex_unlock(&state->thread_mutex);
    return (st == _MC_THREAD_PAUSED);
}
/* HDMI device port setting */
static void maru_hdmi_input_setting(MaruExtInputState *state)
{
    MaruExtInputParam *param = state->param;
    param->top = 0;

    hdmi_input = param->stack[0];
}

static void load_yuv_image(void* fb, enum input_type input, char *path)
{
    int yuv_fd = 0;
    int nread = 0;
    int offset = 0;
    int width, height;
    char image_path[PATH_MAX] = {0,};
    const char *file_name;
    if (path == NULL) {
        LOG_SEVERE("Failed to get external input image path\n");
        return;
    }

    file_name = dst_res[input].filename;

    width = FULLHD_WIDTH;
    height = FULLHD_HEIGHT;
    if ((input == ATV) && (atv_lock == 0)) {
        snprintf(image_path, sizeof(image_path), "%s/%s_%dx%d.rgb", path, "UNLOCKED_ATV", width, height);
    } else if (input == HDMI) {
        snprintf(image_path, sizeof(image_path), "%s/%s%d_%dx%d.rgb", path, file_name, hdmi_input + 1, width, height);
    } else {
        snprintf(image_path, sizeof(image_path), "%s/%s_%dx%d.rgb", path, file_name, width, height);
    }
    LOG_INFO("load %s file\n", image_path);
    if ((yuv_fd = open(image_path, O_RDONLY | O_BINARY)) == -1)
    {
        LOG_SEVERE("Failed to open yuv image file. errstr(%s)\n", strerror(errno));
        return;
    }

    do {
        offset += nread;
        nread = read(yuv_fd, fb+offset, 128);
    } while(nread > 0);
}

static void maru_extinput_device_start_preview(MaruExtInputState *state, enum input_type input)
{
    MaruExtInputParam *param = state->param;
    param->top = 0;
    if (maru_extinput_get_rgb() == NULL)
        maru_extinput_alloc_rgb(FULLHD_HEIGHT * FULLHD_WIDTH * 4, input, state->stillimg);
    else
        maru_extinput_get_rgb();
    LOG_TRACE("Starting preview \n");
    qemu_mutex_lock(&state->thread_mutex);
    state->streamon = _MC_THREAD_STREAMON;
    qemu_mutex_unlock(&state->thread_mutex);
}

static void maru_extinput_device_stop_preview(MaruExtInputState *state)
{
    MaruExtInputParam *param = state->param;
    param->top = 0;

    if (is_streamon(state)) {
        qemu_mutex_lock(&state->thread_mutex);
        state->streamon = _MC_THREAD_STREAMOFF;
        qemu_mutex_unlock(&state->thread_mutex);
        maru_extinput_release_rgb();
    }

    LOG_INFO("Stopping preview  %d\n", atomic_read(&rgb_ref));
}

/* ATV lock status setting */
static void maru_set_atv_lock(MaruExtInputState *state)
{
    MaruExtInputParam *param = state->param;
    param->top = 0;

    LOG_INFO("lock state is changed : (%d) to (%d)\n", atv_lock, param->stack[0]);
    atv_lock = param->stack[0];

    if (state->streamon == _MC_THREAD_STREAMON) {
        maru_extinput_device_stop_preview(state);

        /* wait all frame is cleared */
        while (maru_extinput_get_ref() != 0)
            usleep(100);

        maru_extinput_device_start_preview(state, ATV);
    } else {
        LOG_TRACE("not streamon state. do nothing.\n");
    }
}

static int check_resolution(uint32_t width, uint32_t height)
{
    uint32_t index;
    uint32_t array_size;

    array_size = ARRAY_SIZE(supported_dst_frames);
    for (index = 0; index < array_size; index++) {
        if (supported_dst_frames[index].width == width
                && supported_dst_frames[index].height == height) {
            break;
        }
    }
    if (index == array_size) {
        LOG_SEVERE("Not supported width/height: (%d/%d)\n", width, height);
        return -1;
    }

    return 0;
}

static void maru_extinput_device_s_ctrl(MaruExtInputState *state, enum input_type input)
{
    uint32_t ctrl_id = 0;
    MaruExtInputParam *param = state->param;
    param->top = 0;

    ctrl_id = param->stack[0];
    switch (ctrl_id) {
    case V4L2_CID_BRIGHTNESS:
    case V4L2_CID_CONTRAST:
    case V4L2_CID_SATURATION:
    case V4L2_CID_SHARPNESS:
    case V4L2_CID_HUE:
        LOG_WARNING("%d is set to the value of the %d, do nothing..\n", param->stack[1], ctrl_id);
        break;
    case V4L2_CID_DV_VIDEO_OUTPUT:
        LOG_INFO("%d is set to the value of the VIDEO_OUTPUT stream:%d\n", param->stack[1], is_streamon(state));
        if (is_streamon(state)) {
            maru_extinput_set_output(param->stack[1]);
            maru_extinput_render(rgb_data, FULLHD_WIDTH, FULLHD_HEIGHT);
        }
        break;
    default:
        LOG_SEVERE("Our emulator does not support this control: 0x%x\n", ctrl_id);
        param->errCode = EINVAL;
        return;
    }
}

static void maru_extinput_device_s_ext_ctrls(MaruExtInputState *state, enum input_type input)
{
    struct ext_resolution *res = NULL;
    MaruExtInputParam *param = state->param;

    param->top = 0;

    res = &dst_res[input];

    if (check_resolution(param->stack[0], param->stack[1]) < 0) {
        LOG_SEVERE("Failed to set video resolution: width:height(%d:%d), errstr(%s)\n",
                param->stack[0], param->stack[1], strerror(errno));
        param->errCode = EINVAL;
        return;
    }

    res->width = param->stack[0];
    res->height = param->stack[1];

    LOG_TRACE("Set the control : w:h(%dx%d) %d\n", res->width, res->height, input);
}

static void maru_extinput_device_g_ext_ctrls(MaruExtInputState *state, enum input_type input)
{
    MaruExtInputParam *param = state->param;
    struct ext_resolution *res = &dst_res[input];

    param->top = 0;
    param->stack[0] = res->width;
    param->stack[1] = res->height;
    LOG_TRACE("Get the control : w:h(%dx%d)\n", res->width, res->height);
}

static void maru_extinput_device_open(MaruExtInputState *state, enum input_type input)
{
    MaruExtInputParam *param = state->param;
    param->top = 0;
    LOG_TRACE("open %s device \n", dst_res[input].filename);
}

static void maru_extinput_device_close(MaruExtInputState *state)
{
    if (!is_stream_paused(state))
        maru_extinput_device_stop_preview(state);
    LOG_INFO("Closed\n");
}

/*
 * HDMI functions
 */
static void maru_hdmi_device_s_fmt(MaruExtInputState *state)
{
    MaruExtInputParam *param = state->param;

    param->top = 0;

    LOG_TRACE("Set the format: fmt(%c%c%c%C)\n",
            (char)(param->stack[0]),
            (char)(param->stack[0] >> 8),
            (char)(param->stack[0] >> 16),
            (char)(param->stack[0] >> 24));
}

static void maru_hdmi_device_g_fmt(MaruExtInputState *state)
{
    MaruExtInputParam *param = state->param;

    param->top = 0;

    LOG_TRACE("Get the format\n");
}

/*
 * Composite functions
 */
static void maru_composite_device_s_input(MaruExtInputState *state)
{
    uint32_t input;
    MaruExtInputParam *param = state->param;
    param->top = 0;

    input = param->stack[0];
    if (input == AV || input == ATV) {
        composite_input = input;
    } else {
        LOG_SEVERE("This input(%d) is not supported\n", input);
        param->errCode = EINVAL;
    }
}
/*
 *  I/O functions
 */
static inline uint32_t
maru_extinput_mmio_read(void *opaque, hwaddr offset)
{
    uint32_t ret = 0;
    MaruExtInputState *state = (MaruExtInputState *)opaque;

    switch (offset & 0xFF) {
    case MARU_EXTINPUT_PLATFORM_TYPE:
        ret = state->platform_type;
        break;
    case MARU_EXTINPUT_CMD_ISR:
        qemu_mutex_lock(&state->thread_mutex);
        ret = state->isr;
        if (ret != 0) {
            pci_set_irq(&state->dev, 0);
            state->isr = 0;
        }
        qemu_mutex_unlock(&state->thread_mutex);
        break;
    case MARU_EXTINPUT_CMD_ISR_STATE:
        qemu_mutex_lock(&state->thread_mutex);
        ret = state->isr_state;
        if (ret != 0) {
            state->isr_state = 0;
        }
        qemu_mutex_unlock(&state->thread_mutex);
        break;
    case MARU_EXTINPUT_ONOFF_STATE:
        ret = onoff_state;
        break;
    case MARU_EXTINPUT_CMD_G_DATA:
        ret = state->param->stack[state->param->top++];
        break;
    case MARU_HDMI_CMD_OPEN:
    case MARU_HDMI_CMD_CLOSE:
    case MARU_HDMI_CMD_START_PREVIEW:
    case MARU_HDMI_CMD_STOP_PREVIEW:
    case MARU_HDMI_CMD_S_FMT:
    case MARU_HDMI_CMD_G_FMT:
    case MARU_HDMI_CMD_S_CTRL:
    case MARU_HDMI_CMD_S_EXT_CTRLS:
    case MARU_HDMI_CMD_G_EXT_CTRLS:
    case MARU_COMPOSITE_CMD_OPEN:
    case MARU_COMPOSITE_CMD_CLOSE:
    case MARU_COMPOSITE_CMD_START_PREVIEW:
    case MARU_COMPOSITE_CMD_STOP_PREVIEW:
    case MARU_COMPOSITE_CMD_S_INPUT:
    case MARU_COMPOSITE_CMD_S_CTRL:
    case MARU_COMPOSITE_CMD_G_EXT_CTRLS:
    case MARU_COMPONENT_CMD_OPEN:
    case MARU_COMPONENT_CMD_CLOSE:
    case MARU_COMPONENT_CMD_START_PREVIEW:
    case MARU_COMPONENT_CMD_STOP_PREVIEW:
    case MARU_COMPONENT_CMD_S_CTRL:
    case MARU_COMPONENT_CMD_S_EXT_CTRLS:
    case MARU_COMPONENT_CMD_G_EXT_CTRLS:
    case MARU_SWITCH_CMD_S_INPUT:
    case MARU_ATV_LOCK_STATUS:
        ret = state->param->errCode;
        state->param->errCode = 0;
        break;
    default:
        LOG_SEVERE("Not supported command: 0x%x\n", offset);
        ret = EINVAL;
        break;
    }
    return ret;
}

static inline void
maru_extinput_mmio_write(void *opaque, hwaddr offset, uint32_t value)
{
    MaruExtInputState *state = (MaruExtInputState *)opaque;

    LOG_TRACE("Enter write mmio 0x%x\n", offset & 0xFF);

    switch (offset & 0xFF) {
    case MARU_EXTINPUT_CMD_S_DATA:
        state->param->stack[state->param->top++] = value;
        break;
    case MARU_EXTINPUT_CMD_DATACLR:
        memset(state->param, 0, sizeof(MaruExtInputParam));
        break;
    case MARU_HDMI_CMD_OPEN:
        maru_extinput_device_open(state, HDMI);
        break;
    case MARU_HDMI_CMD_CLOSE:
        maru_extinput_device_close(state);
        break;
    case MARU_HDMI_CMD_START_PREVIEW:
        maru_extinput_device_start_preview(state, HDMI);
        break;
    case MARU_HDMI_CMD_STOP_PREVIEW:
        maru_extinput_device_stop_preview(state);
        memset(state->vaddr, 0, MARU_EXTINPUT_MEM_SIZE);
        break;
    case MARU_HDMI_CMD_S_FMT:
        maru_hdmi_device_s_fmt(state);
        break;
    case MARU_HDMI_CMD_G_FMT:
        maru_hdmi_device_g_fmt(state);
        break;
    case MARU_HDMI_CMD_S_CTRL:
        maru_extinput_device_s_ctrl(state, HDMI);
        break;
    case MARU_HDMI_CMD_S_EXT_CTRLS:
        maru_extinput_device_s_ext_ctrls(state, HDMI);
        break;
    case MARU_HDMI_CMD_G_EXT_CTRLS:
        maru_extinput_device_g_ext_ctrls(state, HDMI);
        break;
    case MARU_COMPOSITE_CMD_OPEN:
        maru_extinput_device_open(state, AV);
        break;
    case MARU_COMPOSITE_CMD_CLOSE:
        maru_extinput_device_close(state);
        break;
    case MARU_COMPOSITE_CMD_START_PREVIEW:
        if (composite_input == AV) {
            maru_extinput_device_start_preview(state, AV);
        } else if (composite_input == ATV) {
            maru_extinput_device_start_preview(state, ATV);
        }
        break;
    case MARU_COMPOSITE_CMD_STOP_PREVIEW:
        maru_extinput_device_stop_preview(state);
        memset(state->vaddr, 0, MARU_EXTINPUT_MEM_SIZE);
        break;
    case MARU_COMPOSITE_CMD_S_INPUT:
        maru_composite_device_s_input(state);
        break;
    case MARU_COMPOSITE_CMD_S_CTRL:
        maru_extinput_device_s_ctrl(state, AV);
        break;
    case MARU_COMPOSITE_CMD_G_EXT_CTRLS:
        maru_extinput_device_g_ext_ctrls(state, AV);
        break;
    case MARU_COMPONENT_CMD_OPEN:
        maru_extinput_device_open(state, COMPONENT);
        break;
    case MARU_COMPONENT_CMD_CLOSE:
        maru_extinput_device_close(state);
        break;
    case MARU_COMPONENT_CMD_START_PREVIEW:
        maru_extinput_device_start_preview(state, COMPONENT);
        break;
    case MARU_COMPONENT_CMD_STOP_PREVIEW:
        maru_extinput_device_stop_preview(state);
        memset(state->vaddr, 0, MARU_EXTINPUT_MEM_SIZE);
        break;
    case MARU_COMPONENT_CMD_S_CTRL:
        maru_extinput_device_s_ctrl(state, COMPONENT);
        break;
    case MARU_COMPONENT_CMD_S_EXT_CTRLS:
        maru_extinput_device_s_ext_ctrls(state, COMPONENT);
        break;
    case MARU_COMPONENT_CMD_G_EXT_CTRLS:
        maru_extinput_device_g_ext_ctrls(state, COMPONENT);
        break;
    case MARU_SWITCH_CMD_S_INPUT:
        maru_hdmi_input_setting(state);
        break;
    case MARU_ATV_LOCK_STATUS:
        maru_set_atv_lock(state);
        break;
    default:
        LOG_SEVERE("Not supported command: 0x%x\n", offset);
        break;
    }
}

static uint64_t maru_sysctl_readfn(void *opaque, hwaddr addr,
                                   unsigned size) {
    return maru_extinput_mmio_read(opaque, addr);
}

static void maru_sysctl_writefn(void *opaque, hwaddr addr,
                                uint64_t value, unsigned size) {
    maru_extinput_mmio_write(opaque, addr,size);
}

static const MemoryRegionOps maru_extinput_mmio_ops = {
    .read = maru_sysctl_readfn,
    .write = maru_sysctl_writefn,
    .endianness = DEVICE_LITTLE_ENDIAN,
};

/*
 *  QEMU bottom half funtion
 */
static void maru_extinput_tx_bh(void *opaque)
{
    MaruExtInputState *state = (MaruExtInputState *)opaque;

    qemu_mutex_lock(&state->thread_mutex);
    if (state->isr) {
        pci_set_irq(&state->dev, 1);
    }
    qemu_mutex_unlock(&state->thread_mutex);
}

/*
 *  send external input state
 */
void send_to_extinput(uint32_t change_state, uint32_t bitmap)
{
    qemu_mutex_lock(&extinput_state->thread_mutex);
    onoff_state = 0;
    onoff_state = change_state << 16;
    onoff_state |= bitmap;
    extinput_state->isr |= 0x01;   /* set a flag of rasing a interrupt */
    extinput_state->isr_state = _ISR_EXTINPUT;
    qemu_bh_schedule(extinput_state->tx_bh);
    qemu_mutex_unlock(&extinput_state->thread_mutex);
}

static int maru_extinput_set_platform_type(MaruExtInputState* s)
{
    /* if we use this option, we should check opts validation here */

    s->platform_type = 0;
    return 0;
}

/*
 *  Initialization function
 */
static void maru_extinput_initfn(PCIDevice *dev, Error **errp)
{
    WorkQueueObject *wqobj;
    WSIObject *wsiobj;
    bool ambiguous;
    uint8_t *pci_conf = NULL;
    extinput_state = DO_UPCAST(MaruExtInputState, dev, dev);
    pci_conf = extinput_state->dev.config;

    if( maru_extinput_set_platform_type(extinput_state) != 0)
        return;
    wqobj = workqueueobject_create(&ambiguous);

    if (ambiguous) {
        LOG_SEVERE("ambiguous work queue, set 'render_queue' property");
        return;
    }

    if (!wqobj) {
        LOG_SEVERE("unable to create work queue");
        return;
    }

    wsiobj = wsiobject_find(extinput_state->wsi);

    if (!wsiobj) {
        LOG_SEVERE("winsys interface '%s' not found", extinput_state->wsi);
        return;
    }

    g_render_queue = wqobj->wq;
    g_wsi = wsiobj->wsi;

    pci_config_set_interrupt_pin(pci_conf, 0x03);

    memory_region_init_ram(&extinput_state->vram, NULL, "maruextinput.ram", MARU_EXTINPUT_MEM_SIZE, &error_abort);
    extinput_state->vaddr = memory_region_get_ram_ptr(&extinput_state->vram);
    memset(extinput_state->vaddr, 0, MARU_EXTINPUT_MEM_SIZE);

    memory_region_init_io(&extinput_state->mmio,
            NULL,
            &maru_extinput_mmio_ops,
            extinput_state,
            "maru-extinput-mmio",
            MARU_EXTINPUT_REG_SIZE);

    pci_register_bar(&extinput_state->dev, 0, PCI_BASE_ADDRESS_MEM_PREFETCH, &extinput_state->vram);
    pci_register_bar(&extinput_state->dev, 1, PCI_BASE_ADDRESS_SPACE_MEMORY, &extinput_state->mmio);

    /* for worker thread */
    extinput_state->param = (MaruExtInputParam *)g_malloc0(sizeof(MaruExtInputParam));

    qemu_mutex_init(&extinput_state->thread_mutex);
    extinput_state->streamon = _MC_THREAD_PAUSED;

    extinput_state->tx_bh = qemu_bh_new(maru_extinput_tx_bh, extinput_state);
    LOG_INFO("[%s] external input device was initialized.\n", __func__);

    return;
}

/*
 *  Termination function
 */
static void maru_extinput_exitfn(PCIDevice *pci_dev)
{
    MaruExtInputState *s =
        OBJECT_CHECK(MaruExtInputState, pci_dev, MARU_PCI_EXTERNAL_INPUT_DEVICE_NAME);

    g_free(s->param);
    qemu_mutex_destroy(&s->thread_mutex);

    LOG_INFO("[%s] external input device was released.\n", __func__);
}

int maru_external_input_pci_init(PCIBus *bus)
{
    LOG_INFO("[%s] external input device was initialized.\n", __func__);
    pci_create_simple(bus, -1, MARU_PCI_EXTERNAL_INPUT_DEVICE_NAME);

    return 0;
}

#ifdef QTEST_TIZEN
/**
 * @test  UTC_EXTINPUT_TEST02
 * @sut   CHECKRESOLUTION
 * @brief Check invalid resolution. External-Input can support 640X480, 1920x1080
 * @flow  #02-01 call check_resolution with invalid width
 *        #02-02 call check_resolution with invalid height
 *        #02-03 call check_resolution with unsupported width, height
 * @type  Error Condition
 * @input #02-01 1280, 480
 *        #02-02 1920, 1280
 *        #02-03 720, 640
 */
static void qtest_extinput_02(MaruExtInputState *state)
{
    int ret = 0;

    /* flow #02-01 */
    ret = check_resolution(1280, 480);
    if (ret < 0) {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST02] #02-01 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST02] #02-01 : FAIL\n");
    }

    /* flow #02-02 */
    ret = check_resolution(1920, 1280);
    if (ret < 0) {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST02] #02-02 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST02] #02-02 : FAIL\n");
    }

    /* flow #02-03 */
    ret = check_resolution(720, 640);
    if (ret < 0) {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST02] #02-03 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST02] #02-03 : FAIL\n");
    }
}

/**
 * @test  UTC_EXTINPUT_TEST03
 * @sut   CHECKRESOLUTION
 * @brief Check valid resolution. External-Input can support 640X480, 1920x1080
 * @flow  #03-01 call check_resolution with supported width, height
 *        #03-02 call check_resolution with supported width, height
 * @type  Error Condition
 * @input #03-01 640, 480
 *        #03-02 1920, 1080
 */
static void qtest_extinput_03(MaruExtInputState *state)
{
    int ret = 0;

    /* flow #03-01 */
    ret = check_resolution(640, 480);
    if (ret < 0) {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST03] #03-01 : FAIL\n");
    } else {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST03] #03-01 : SUCCESS\n");
    }

    /* flow #03-02 */
    ret = check_resolution(1920, 1080);
    if (ret < 0) {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST03] #03-02 : FAIL\n");
    } else {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST03] #03-02 : SUCCESS\n");
    }
}

/**
 * @test  UTC_EXTINPUT_TEST04
 * @sut   CHECKSTREAMON
 * @brief check streaming status after device_open
 * @flow  #04-01 call is_streamon function after device_open
 *        #04-02 call is_stream_paused function after device_open
 * @type  Error Condition
 * @input #04-01 external input virtual device state
 *        #04-02 external input virtual device state
 */
static void qtest_extinput_04(MaruExtInputState *state)
{
    int ret = 0;

    /* open ATV device */
    maru_extinput_device_open(state, ATV);

    /* flow #04-01 */
    ret = is_streamon(state);
    if (ret == 0) {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST04] #04-01 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST04] #04-01 : FAIL\n");
    }

    /* flow #04-02 */
    ret = is_stream_paused(state);
    if (ret != 0) {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST04] #04-02 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST04] #04-02 : FAIL\n");
    }

    /* close ATV device */
    maru_extinput_device_close(state);
}

/**
 * @test  UTC_EXTINPUT_TEST05
 * @sut   CHECKSTREAMON
 * @brief check streaming status after streaming start
 * @flow  #04-01 call is_streamon function after start_preview
 *        #04-02 call is_stream_paused function after start_preview
 * @type  Error Condition
 * @input #04-01 external input virtual device state
 *        #04-02 external input virtual device state
 */
static void qtest_extinput_05(MaruExtInputState *state)
{
    int ret = 0;

    /* open ATV device */
    maru_extinput_device_open(state, ATV);

    /* start streaming */
    maru_extinput_device_start_preview(state, ATV);

    /* flow #05-01 */
    ret = is_streamon(state);
    if (ret != 0) {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST05] #05-01 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST05] #05-01 : FAIL\n");
    }

    /* flow #05-02 */
    ret = is_stream_paused(state);
    if (ret == 0) {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST05] #05-02 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST05] #05-02 : FAIL\n");
    }

    /* close ATV device */
    maru_extinput_device_close(state);
}

/**
 * @test  UTC_EXTINPUT_TEST06
 * @sut   CHECKSTREAMON
 * @brief check streaming status after streaming stop
 * @flow  #06-01 call is_streamon function after stop_preview
 *        #06-02 call is_stream_paused function after stop_preview
 * @type  Error Condition
 * @input #06-01 external input virtual device state
 *        #06-02 external input virtual device state
 */
static void qtest_extinput_06(MaruExtInputState *state)
{
    int ret = 0;

    /* open ATV device */
    maru_extinput_device_open(state, ATV);

    /* start streaming */
    maru_extinput_device_start_preview(state, ATV);

    /* stop streaming */
    maru_extinput_device_stop_preview(state);

    /* flow #06-01 */
    ret = is_streamon(state);
    if (ret == 0) {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST06] #06-01 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST06] #06-01 : FAIL\n");
    }

    /* flow #06-02 */
    ret = is_stream_paused(state);
    if (ret != 0) {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST06] #06-02 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST06] #06-02 : FAIL\n");
    }

    /* close ATV device */
    maru_extinput_device_close(state);
}

/**
 * @test  UTC_EXTINPUT_TEST07
 * @sut   CHECKSTREAMON
 * @brief check streaming status after device_close
 * @flow  #07-01 call is_streamon function after device_close
 *        #07-02 call is_stream_paused function after device_close
 * @type  Error Condition
 * @input #07-01 external input virtual device state
 *        #07-02 external input virtual device state
 */
static void qtest_extinput_07(MaruExtInputState *state)
{
    int ret = 0;

    /* open ATV device */
    maru_extinput_device_open(state, ATV);

    /* close ATV device */
    maru_extinput_device_close(state);

    /* flow #07-01 */
    ret = is_streamon(state);
    if (ret == 0) {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST07] #07-01 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST07] #07-01 : FAIL\n");
    }

    /* flow #07-02 */
    ret = is_stream_paused(state);
    if (ret != 0) {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST07] #07-02 : SUCCESS\n");
    } else {
        LOG_INFO("[QTEST][EXTERNALINPUT][UTC_EXTINPUT_TEST07] #07-02 : FAIL\n");
    }
}

static int maru_extinput_qtest_initfn(PCIDevice *dev)
{
    int ret = 0;
    extinput_state = DO_UPCAST(MaruExtInputState, dev, dev);

    LOG_INFO("initialize external input device for qtest \n");
    ret = maru_extinput_initfn(dev);
    if (ret < 0) {
        LOG_SEVERE("failed to initialize external input device.\n");
        return ret;
    }

    /* check resolution */
    qtest_extinput_02(extinput_state);
    qtest_extinput_03(extinput_state);

    /* check streaming state */
    qtest_extinput_04(extinput_state);
    qtest_extinput_05(extinput_state);
    qtest_extinput_06(extinput_state);
    qtest_extinput_07(extinput_state);

    return 0;
}
#endif //QTEST_TIZEN

static void maru_extinput_reset(DeviceState *dev)
{
    LOG_INFO("extinput reset. \n");

    maru_extinput_device_close(extinput_state);
}

static Property maru_extinput_props[] = {
    DEFINE_PROP_STRING("stillimg", MaruExtInputState, stillimg),
    DEFINE_PROP_STRING("wsi", MaruExtInputState, wsi),
    DEFINE_PROP_END_OF_LIST(),
};

static void maru_external_input_pci_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    PCIDeviceClass *k = PCI_DEVICE_CLASS(klass);

#ifdef QTEST_TIZEN
    k->init = maru_extinput_qtest_initfn;
#else
    k->realize = maru_extinput_initfn;
#endif //QTEST_TIZEN
    k->exit = maru_extinput_exitfn;
    k->vendor_id = PCI_VENDOR_ID_TIZEN;
    k->device_id = PCI_DEVICE_ID_VIRTUAL_EXTERNAL_INPUT;
    k->class_id = PCI_CLASS_OTHERS;
    //dc->props = maru_extinput_props;
    dc->desc = "MARU Virtual External Input device for Tizen emulator";
    dc->reset = maru_extinput_reset;
    device_class_set_props(dc,maru_extinput_props);
}

static TypeInfo maru_external_input_info = {
    .name          = MARU_PCI_EXTERNAL_INPUT_DEVICE_NAME,
    .parent        = TYPE_PCI_DEVICE,
    .instance_size = sizeof(MaruExtInputState),
    .class_init    = maru_external_input_pci_class_init,
    .interfaces = (InterfaceInfo[]) {
        { INTERFACE_PCIE_DEVICE },
        { INTERFACE_CONVENTIONAL_PCI_DEVICE },
        { }
    },

};

static void maru_external_input_pci_register_types(void)
{
    type_register_static(&maru_external_input_info);
}

type_init(maru_external_input_pci_register_types)
