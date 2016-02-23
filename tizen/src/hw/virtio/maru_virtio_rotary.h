/*
 * Maru Virtio Rotary Device
 *
 * Copyright (c) 2014 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  Jinhyung Jo <jinhyung.jo@samsung.com>
 *  Sangho Park <sangho1206.park@samsung.com>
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


#ifndef MARU_ROTARY_H_
#define MARU_ROTARY_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "hw/virtio/virtio.h"

/* number of queue must be power of 2 */
#define ROTARY_QUEUE_SIZE   32

typedef struct MrRotaryEvent {
    int32_t delta;
    int32_t type;
} MrRotaryEvent;

typedef struct VirtIORotaryQueue {
    uint32_t count;
    uint32_t rptr;
    uint32_t wptr;
    MrRotaryEvent event[ROTARY_QUEUE_SIZE];
} VirtIORotaryQueue;

typedef struct VirtIORotary {
    VirtIODevice        vdev;
    VirtQueue           *vq;
    DeviceState         *qdev;

    QEMUBH              *bh;
    QemuMutex           mutex;
    bool                avail; /* is guest inbuf avail */
    VirtIORotaryQueue   queue;
} VirtIORotary;

#define TYPE_VIRTIO_MARU_ROTARY "virtio-maru-rotary-device"
#define VIRTIO_MARU_ROTARY(obj) \
        OBJECT_CHECK(VirtIORotary, (obj), TYPE_VIRTIO_MARU_ROTARY)

void maru_rotary_event(int32_t delta, int32_t type);

#ifdef __cplusplus
}
#endif

#endif /* MARU_ROTARY_H_ */
