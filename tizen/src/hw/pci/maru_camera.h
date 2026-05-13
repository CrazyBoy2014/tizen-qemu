/*
 * Common header of MARU Virtual Camera device.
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

#ifndef _MARU_CAMERA_H_
#define _MARU_CAMERA_H_

#include "hw/pci/pci.h"
#include "hw/pci/pci_device.h"
#include "qemu/thread.h"

#define MARUCAM_SKIPFRAMES    2

#define MARUCAM_THREAD_NAME    "marucam_worker_thread"

/* must sync with GUEST camera_driver */
#define MARUCAM_CMD_INIT           0x00
#define MARUCAM_CMD_OPEN           0x04
#define MARUCAM_CMD_CLOSE          0x08
#define MARUCAM_CMD_ISR            0x0C
#define MARUCAM_CMD_STREAMON       0x10
#define MARUCAM_CMD_STREAMOFF      0x14
#define MARUCAM_CMD_S_PARM         0x18
#define MARUCAM_CMD_G_PARM         0x1C
#define MARUCAM_CMD_ENUM_FMT       0x20
#define MARUCAM_CMD_TRY_FMT        0x24
#define MARUCAM_CMD_S_FMT          0x28
#define MARUCAM_CMD_G_FMT          0x2C
#define MARUCAM_CMD_QUERYCTRL      0x30
#define MARUCAM_CMD_S_CTRL         0x34
#define MARUCAM_CMD_G_CTRL         0x38
#define MARUCAM_CMD_ENUM_FSIZES    0x3C
#define MARUCAM_CMD_ENUM_FINTV     0x40
#define MARUCAM_CMD_REQFRAME       0x44
#define MARUCAM_CMD_EXIT           0x48

enum {
    _MC_THREAD_PAUSED,
    _MC_THREAD_STREAMON,
    _MC_THREAD_STREAMOFF,
};

#define MARUCAM_CTRL_VALUE_MAX      20
#define MARUCAM_CTRL_VALUE_MIN      1
#define MARUCAM_CTRL_VALUE_MID      10
#define MARUCAM_CTRL_VALUE_STEP     1

typedef struct MaruCamState MaruCamState;

typedef struct MaruCamBackend {
    MaruCamState        *state;

    uint32_t            type;

    void (*init)(MaruCamState *state);
    void (*release)(MaruCamState *state);
    void (*reset)(MaruCamState *state);
    void (*open)(MaruCamState *state);
    void (*close)(MaruCamState *state);
    void (*stream_on)(MaruCamState *state);
    void (*stream_off)(MaruCamState *state);
    void (*s_parm)(MaruCamState *state);
    void (*g_parm)(MaruCamState *state);
    void (*enum_fmt)(MaruCamState *state);
    void (*try_fmt)(MaruCamState *state);
    void (*s_fmt)(MaruCamState *state);
    void (*g_fmt)(MaruCamState *state);
    void (*query_ctrl)(MaruCamState *state);
    void (*s_ctrl)(MaruCamState *state);
    void (*g_ctrl)(MaruCamState *state);
    void (*enum_framesizes)(MaruCamState *state);
    void (*enum_frameintervals)(MaruCamState *state);
} MaruCamBackend;

struct MaruCamState {
    PCIDevice           dev;
    QemuThread          thread_id;
    QemuMutex           thread_mutex;
    QemuCond            thread_cond;
    QEMUBH              *tx_bh;

    bool                initialized;
    bool                destroying;
    void                *fb_ptr;     /* fbmem ptr */
    void                *io_ptr;     /* iomem ptr */
    uint32_t            isr;
    uint32_t            streamon;
    uint32_t            buf_size;
    uint32_t            req_frame;
    uint32_t            ret_val;

    /* Properties */
    uint8_t             index;  /* device index (0 or 1)*/
    char                *path;  /* image file path */

    MemoryRegion        fbmem;
    MemoryRegion        iomem;
    MemoryRegion        ioreg;

    MaruCamBackend      *backend;
};

MaruCamBackend *marucam_native_backend_create(MaruCamState *state);
MaruCamBackend *marucam_virtual_backend_create(MaruCamState *state);

int marucam_device_check(void);

int maru_camera_pci_init(PCIBus *bus);

#endif  /* _MARU_CAMERA_H_ */
