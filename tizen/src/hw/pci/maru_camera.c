/*
 * Common implementation of MARU Virtual Camera device by PCI bus.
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


#include <stdarg.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include <signal.h>

#include "qemu/osdep.h"
#include "qemu-common.h"
#include "qemu/main-loop.h"
#include "qapi/error.h"
#include "exec/cpu-common.h"

#include "maru_camera.h"
#include "hw/qdev-properties.h"
#include "hw/maru_device_ids.h"
#include "debug_ch.h"

MULTI_DEBUG_CHANNEL(tizen, camera);

#define MARU_PCI_CAMERA_DEVICE_NAME     "maru-camera"

/* PCI region size must be pow2.               */
/* set to 1024(2^10) * 1024(2^10) * 4(2^2) = 4,194,304(2^22) */
#define MARUCAM_MEM_SIZE      (1 << 22)
#define MARUCAM_REG_SIZE      (1 << 8)             /* 64 * 4Byte = 256(2^8) */
/* RAM type region must be at least 4KB */
#define MARUCAM_IOMEM_SIZE    (1 << 12)             /* 4096Byte(2^12) */

/*
 *  I/O functions
 */
static inline uint32_t
marucam_mmio_read(void *opaque, hwaddr offset)
{
    uint32_t ret = 0;
    MaruCamState *state = (MaruCamState *)opaque;

    switch (offset & 0xFF) {
    /* Passes the index into the kernel driver */
    case MARUCAM_CMD_INIT:
        ret = state->index;
        break;
    /* return isr value and clear the interrupt signal */
    case MARUCAM_CMD_ISR:
        qemu_mutex_lock(&state->thread_mutex);
        ret = state->isr;
        if (ret != 0) {
            pci_set_irq(&state->dev, 0);
            state->isr = 0;
        }
        qemu_mutex_unlock(&state->thread_mutex);
        break;
    case MARUCAM_CMD_OPEN:
    case MARUCAM_CMD_CLOSE:
    case MARUCAM_CMD_STREAMON:
    case MARUCAM_CMD_STREAMOFF:
    case MARUCAM_CMD_S_PARM:
    case MARUCAM_CMD_G_PARM:
    case MARUCAM_CMD_ENUM_FMT:
    case MARUCAM_CMD_TRY_FMT:
    case MARUCAM_CMD_S_FMT:
    case MARUCAM_CMD_G_FMT:
    case MARUCAM_CMD_QUERYCTRL:
    case MARUCAM_CMD_S_CTRL:
    case MARUCAM_CMD_G_CTRL:
    case MARUCAM_CMD_ENUM_FSIZES:
    case MARUCAM_CMD_ENUM_FINTV:
    case MARUCAM_CMD_EXIT:
        ret = state->ret_val;
        break;
    case MARUCAM_CMD_REQFRAME:
        qemu_mutex_lock(&state->thread_mutex);
        ret = state->req_frame - 1;
        qemu_mutex_unlock(&state->thread_mutex);
    default:
        ERR("Not supported command: 0x%x\n", offset);
        ret = EINVAL;
        break;
    }
    return ret;
}

static inline void
marucam_mmio_write(void *opaque, hwaddr offset, uint32_t value)
{
    MaruCamState *state = (MaruCamState *)opaque;

    if (state->backend == NULL) {
        ERR("There is no camera device\n");
        state->ret_val = ENODEV;
        return;
    }

    state->ret_val = 0;
    switch (offset & 0xFF) {
    case MARUCAM_CMD_OPEN:
        state->backend->open(state);
        break;
    case MARUCAM_CMD_CLOSE:
        state->backend->close(state);
        break;
    case MARUCAM_CMD_STREAMON:
        state->backend->stream_on(state);
        break;
    case MARUCAM_CMD_STREAMOFF:
        state->backend->stream_off(state);
        memset(state->fb_ptr, 0, MARUCAM_MEM_SIZE);
        break;
    case MARUCAM_CMD_S_PARM:
        state->backend->s_parm(state);
        break;
    case MARUCAM_CMD_G_PARM:
        state->backend->g_parm(state);
        break;
    case MARUCAM_CMD_ENUM_FMT:
        state->backend->enum_fmt(state);
        break;
    case MARUCAM_CMD_TRY_FMT:
        state->backend->try_fmt(state);
        break;
    case MARUCAM_CMD_S_FMT:
        state->backend->s_fmt(state);
        break;
    case MARUCAM_CMD_G_FMT:
        state->backend->g_fmt(state);
        break;
    case MARUCAM_CMD_QUERYCTRL:
        state->backend->query_ctrl(state);
        break;
    case MARUCAM_CMD_S_CTRL:
        state->backend->s_ctrl(state);
        break;
    case MARUCAM_CMD_G_CTRL:
        state->backend->g_ctrl(state);
        break;
    case MARUCAM_CMD_ENUM_FSIZES:
        state->backend->enum_framesizes(state);
        break;
    case MARUCAM_CMD_ENUM_FINTV:
        state->backend->enum_frameintervals(state);
        break;
    case MARUCAM_CMD_REQFRAME:
        qemu_mutex_lock(&state->thread_mutex);
        state->req_frame = value + 1;
        qemu_mutex_unlock(&state->thread_mutex);
        break;
    default:
        ERR("Not supported command: 0x%x\n", offset);
        break;
    }
}
static uint64_t marucam_readfn(void *opaque, hwaddr addr,
                                   unsigned size) {
    return marucam_mmio_read(opaque, addr);
}

static void marucam_writefn(void *opaque, hwaddr addr,
                                uint64_t value, unsigned size) {
    marucam_mmio_write(opaque, addr,size);
}
static const MemoryRegionOps maru_camera_mmio_ops = {
    .read = marucam_readfn,
    .write = marucam_writefn,
    .endianness = DEVICE_LITTLE_ENDIAN,
};

/*
 *  QEMU bottom half funtion
 */
static void marucam_tx_bh(void *opaque)
{
    MaruCamState *state = (MaruCamState *)opaque;

    qemu_mutex_lock(&state->thread_mutex);
    if (state->isr) {
        pci_set_irq(&state->dev, 1);
    }
    qemu_mutex_unlock(&state->thread_mutex);
}

/*
 *  Initialization function
 */

static void marucam_initfn(PCIDevice *dev, Error **errp)
{
    MaruCamState *s = DO_UPCAST(MaruCamState, dev, dev);
    uint8_t *pci_conf = s->dev.config;
    static bool is_used_index[2];
    static bool has_native;

    /* If there is no index property in 'maru-camera' option,
       it gives an index by the following routine. */
    TRACE("[%s] Input index(%d), path(%s)\n", __func__,
          s->index, s->path ? s->path : NULL);
    if (s->index == 0xFF) {
        if (!is_used_index[0]) {
            s->index = 0;
            is_used_index[s->index] = true;
        } else if (!is_used_index[1]) {
            s->index = 1;
            is_used_index[s->index] = true;
        } else {
            WARN("No more available, there are already 2 instances\n");
            return;
        }
    } else if (s->index == 0 || s->index == 1) {
        if (is_used_index[s->index]) {
            WARN("Input index(%u) is already in use\n", s->index);
            return;
        } else {
            is_used_index[s->index] = true;
        }
    } else {
        WARN("Input index(%u) is out of range[0~1]\n", s->index);
        return;
    }

    /* Modify the pin number to avoid interrupt conflicts */
    pci_config_set_interrupt_pin(pci_conf, (0x03 - s->index));

    memory_region_init_ram(&s->fbmem, OBJECT(s), "marucamera.fbmem",
                           MARUCAM_MEM_SIZE, &error_abort);
    s->fb_ptr = memory_region_get_ram_ptr(&s->fbmem);
    memset(s->fb_ptr, 0, MARUCAM_MEM_SIZE);

    memory_region_init_ram(&s->iomem, OBJECT(s), "marucamera.iomem",
                           MARUCAM_IOMEM_SIZE, &error_abort);
    s->io_ptr = memory_region_get_ram_ptr(&s->iomem);
    memset(s->io_ptr, 0, MARUCAM_IOMEM_SIZE);

    memory_region_init_io(&s->ioreg, OBJECT(s),
                          &maru_camera_mmio_ops,
                          s,
                          "maru-camera-mmio",
                          MARUCAM_REG_SIZE);

    pci_register_bar(&s->dev, 0, PCI_BASE_ADDRESS_MEM_PREFETCH, &s->fbmem);
    pci_register_bar(&s->dev, 1, PCI_BASE_ADDRESS_MEM_PREFETCH, &s->iomem);
    pci_register_bar(&s->dev, 2, PCI_BASE_ADDRESS_SPACE_MEMORY, &s->ioreg);

    /* Check available webcam
     * If there is not one, you can use the virtual camera.
     */
    if (s->path || has_native || !marucam_device_check()) {
        INFO("[cam%d] Virtual Camera mode\n", s->index);
        s->backend = marucam_virtual_backend_create(s);
    } else {
        INFO("[cam%d] Native Camera mode\n", s->index);
        s->backend = marucam_native_backend_create(s);
        has_native = true;
    }

    if (s->backend) {
        /* for worker thread */
        qemu_cond_init(&s->thread_cond);
        qemu_mutex_init(&s->thread_mutex);

        s->backend->init(s);

        s->tx_bh = qemu_bh_new(marucam_tx_bh, s);
        INFO("initialize the maru-camera%d device\n", s->index);
    } else {
        s->initialized = false;
        ERR("failed to initialize the maru-camera%d device\n", s->index);
    }

    return;
}

/*
 *  Termination function
 */
static void marucam_exitfn(PCIDevice *pci_dev)
{
    MaruCamState *s =
        OBJECT_CHECK(MaruCamState, pci_dev, MARU_PCI_CAMERA_DEVICE_NAME);

    if (s->initialized) {
        s->backend->release(s);
        qemu_cond_destroy(&s->thread_cond);
        qemu_mutex_destroy(&s->thread_mutex);
    }

    INFO("finalize maru-camera%d device\n", s->index);
}

static void marucam_resetfn(DeviceState *d)
{
    MaruCamState *s = (MaruCamState *)d;

    if (s->initialized) {
        s->backend->reset(s);
        qemu_mutex_lock(&s->thread_mutex);
        s->isr = s->streamon = s->req_frame = s->buf_size = 0;
        qemu_mutex_unlock(&s->thread_mutex);
        memset(s->fb_ptr, 0, MARUCAM_MEM_SIZE);
        memset(s->io_ptr, 0, MARUCAM_IOMEM_SIZE);
        INFO("reset maru-camera%d device\n", s->index);
    }
}

int maru_camera_pci_init(PCIBus *bus)
{
    pci_create_simple(bus, -1, MARU_PCI_CAMERA_DEVICE_NAME);
    return 0;
}

static Property marucam_props[] = {
    DEFINE_PROP_UINT8("index", MaruCamState, index, 0xFF),
    DEFINE_PROP_STRING("path", MaruCamState, path),
    DEFINE_PROP_END_OF_LIST(),
};

static void maru_camera_pci_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    PCIDeviceClass *k = PCI_DEVICE_CLASS(klass);

    k->realize = marucam_initfn;
    k->exit = marucam_exitfn;
    k->vendor_id = PCI_VENDOR_ID_TIZEN;
    k->device_id = PCI_DEVICE_ID_VIRTUAL_CAMERA;
    k->class_id = PCI_CLASS_OTHERS;
    dc->reset = marucam_resetfn;
    device_class_set_props(dc,marucam_props);
    dc->desc = "MARU Virtual Camera device for Tizen emulator";
}

static TypeInfo maru_camera_info = {
    .name          = MARU_PCI_CAMERA_DEVICE_NAME,
    .parent        = TYPE_PCI_DEVICE,
    .instance_size = sizeof(MaruCamState),
    .class_init    = maru_camera_pci_class_init,
    .interfaces = (InterfaceInfo[]) {
        { INTERFACE_PCIE_DEVICE },
        { INTERFACE_CONVENTIONAL_PCI_DEVICE },
        { }
    },

};

static void maru_camera_pci_register_types(void)
{
    type_register_static(&maru_camera_info);
}

type_init(maru_camera_pci_register_types)
