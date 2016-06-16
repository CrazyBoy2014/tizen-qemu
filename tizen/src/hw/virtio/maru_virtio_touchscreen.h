/*
 * Maru Virtio Touchscreen Device
 *
 * Copyright (c) 2011 - 2016 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  SeokYeon Hwang <syeon.hwang@samsung.com>
 *  GiWoong Kim <giwoong.kim@samsung.com>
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


#ifndef MARU_TOUCHSCREEN_H_
#define MARU_TOUCHSCREEN_H_

#include <stdbool.h>
#include "hw/virtio/virtio.h"

#define TYPE_VIRTIO_MARU_TOUCHSCREEN "virtio-maru-touchscreen-device"
#define DEFAULT_MAX_FINGER (1)

typedef struct VirtIOTouchscreen {
    VirtIODevice vdev;
    VirtQueue *vq;
    DeviceState *qdev;

    QemuMutex event_mutex;
    QEMUBH *bh;

    unsigned int max_finger;

    unsigned int event_cnt;
    unsigned int avail_buf_cnt;
} VirtIOTouchscreen;


bool virtio_touchscreen_ready(void);
void virtio_touchscreen_event(int x, int y, int z, int buttons_state);
int virtio_touchscreen_get_max_touch_point(void);

#endif /* MARU_TOUCHSCREEN_H_ */
