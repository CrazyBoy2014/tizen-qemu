/*
 * Maru Virtio Tablet Device
 *
 * Copyright (c) 2015 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  Jinhyung Jo <jinhyung.jo@samsung.com>
 *  SeokYeon Hwang <syeon.hwang@samsung.com>
 *  Sungmin Ha <sungmin82.ha@samsung.com>
 *  Sangho Park <sangho.p@samsung.com>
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
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

#ifndef MARU_TABLET_H_
#define MARU_TABLET_H_

#include "hw/virtio/virtio.h"


#define TYPE_VIRTIO_MARU_TABLET "virtio-maru-tablet-device"
#define VIRTIO_MARU_TABLET(obj) \
        OBJECT_CHECK(VirtIOTablet, (obj), TYPE_VIRTIO_MARU_TABLET)

typedef struct VirtIOTablet
{
    VirtIODevice vdev;
    /* simply a queue into which buffers are posted
    by the guest for consumption by the host */
    VirtQueue *vq;

    QEMUBH *bh;
    DeviceState *qdev;
    QemuMutex mutex;
    bool avail; /* is guest inbuf avail */
} VirtIOTablet;

/* This structure must match the kernel definitions */
typedef struct EmulTabletEvent {
    uint8_t event_type;
    uint32_t x;
    uint32_t y;
    uint32_t btn;
    uint32_t btn_status;
} EmulTabletEvent;

VirtIODevice *maru_virtio_tablet_init(DeviceState *dev);
void maru_virtio_tablet_exit(VirtIODevice *vdev);

void maru_tablet_event(int event_type, int x, int y, int btn, int btn_status);

#endif /* MARU_TABLET_H_ */
