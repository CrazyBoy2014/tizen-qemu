/*
 * Maru Virtio Input Device
 *
 * Copyright (c) 2016 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  SeokYeon Hwang <syeon.hwang@samsung.com>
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

#ifndef __MARU_VIRTIO_INPUT_H__
#define __MARU_VIRTIO_INPUT_H__

#include <stdbool.h>
#include "hw/virtio/virtio.h"

typedef struct VirtIOMaruInput VirtIOMaruInput;
typedef struct VirtIOTouchscreen VirtIOTouchscreen;
typedef struct VirtIOKeyboard VirtIOKeyboard;
typedef struct VirtIOHWKey VirtIOHWKey;
typedef struct VirtIORotary VirtIORotary;

typedef struct touch_event touch_event;
typedef struct keyboard_event keyboard_event;
typedef struct hwkey_event hwkey_event;
typedef struct rotary_event rotary_event;

//
// COMMON
//
struct VirtIOMaruInput {
    VirtIODevice vdev;
    VirtQueue *vq;
    DeviceState *qdev;

    QemuMutex event_mutex;
    QEMUBH *bh;

    uint8_t *events;
    size_t event_size;
    unsigned int event_cnt;
    unsigned int buf_index;
};

//
// TOUCHSCREEN
//
#define TYPE_VIRTIO_MARU_TOUCHSCREEN "virtio-maru-touchscreen-device"
#define DEFAULT_MAX_FINGER (1)

/* This structure must match the kernel definitions */
struct touch_event {
    uint16_t x, y, z;
    uint8_t state;
};

struct VirtIOTouchscreen {
    struct VirtIOMaruInput input;

    unsigned int max_finger;
};

bool virtio_touchscreen_ready(void);
void virtio_touchscreen_event(int x, int y, int z, int buttons_state);
int virtio_touchscreen_get_max_touch_point(void);

//
// KEYBOARD
//
#define TYPE_VIRTIO_MARU_KEYBOARD "virtio-maru-keyboard-device"

/* This structure must match the kernel definitions */
struct keyboard_event {
    uint16_t code;
    uint16_t type;
};

struct VirtIOKeyboard {
    struct VirtIOMaruInput input;

    uint16_t        extension_key;
};

void virtio_keyboard_event(int keycode);

//
// HWKEY
//
#define TYPE_VIRTIO_MARU_HWKEY "virtio-maru-hwkey-device"

/* This structure must match the kernel definitions */
struct hwkey_event {
    uint8_t event_type;
    uint32_t keycode;
};

struct VirtIOHWKey
{
    struct VirtIOMaruInput input;
};

void maru_hwkey_event(int event_type, int keycode);

//
// ROTARY
//
#define TYPE_VIRTIO_MARU_ROTARY "virtio-maru-rotary-device"

struct rotary_event {
    int32_t delta;
    int32_t type;
};

struct VirtIORotary {
    struct VirtIOMaruInput input;
};

void maru_rotary_event(int32_t delta, int32_t type);

#endif // __MARU_VIRTIO_INPUT_H__
