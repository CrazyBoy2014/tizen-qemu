/*
 * Virtio Keyboard Device
 *
 * Copyright (c) 2011 - 2016 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  SeokYeon Hwang <syeon.hwang@samsung.com>
 *  SungMin Ha <sungmin82.ha@samsung.com>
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

#ifndef VIRTIO_KEYBOARD_H_
#define VIRTIO_KEYBOARD_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "qemu/thread.h"
#include "hw/virtio/virtio.h"

#define TYPE_VIRTIO_MARU_KEYBOARD "virtio-maru-keyboard-device"

typedef struct VirtIOKeyboard {
    VirtIODevice    vdev;
    VirtQueue       *vq;
    DeviceState     *qdev;

    QemuMutex       event_mutex;
    QEMUBH          *bh;

    uint16_t        extension_key;

    unsigned int    event_cnt;
    unsigned int    avail_buf_cnt;
} VirtIOKeyboard;

void virtio_keyboard_event(int keycode);

#ifdef __cplusplus
}
#endif

#endif /* VIRTIO_KEYBOARD_H_ */
