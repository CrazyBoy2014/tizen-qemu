/*
 * UI operations
 *
 * Copyright (C) 2015 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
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
 * MA 02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

#include "ui_operations.h"

#include "sysemu/sysemu.h"
#include "ui/input.h"

#include "emul_state.h"
#include "hw/maru_pm.h"
#include "util/new_debug_ch.h"
#include "hw/virtio/maru_virtio_hwkey.h"
#include "hw/virtio/maru_virtio_touchscreen.h"
#include "hw/virtio/maru_virtio_rotary.h"
#include "hw/virtio/maru_virtio_keyboard.h"
#include "hw/pci/maru_brightness.h"
#include "util/device_hotplug.h"

#if defined(CONFIG_JAVA_UI) && !defined(CONFIG_USE_SHM)
#include "display/maru_finger.h"
#include "display/maru_display.h"
#endif

DECLARE_DEBUG_CHANNEL(op_stub);

#define RESUME_KEY_SEND_INTERVAL 500 /* milli-seconds */

void do_hw_key_event(int event_type, int keycode)
{
    LOG_TRACE("HW Key : event_type=%d, keycode=%d\n", event_type, keycode);

    // FIXME: remove workaround
    if (runstate_check(RUN_STATE_SUSPENDED)) {
        if (KEY_PRESSED == event_type) {
            /* home key or power key is used for resume */
            if ((HARD_KEY_HOME == keycode) || (HARD_KEY_POWER == keycode)) {
                LOG_INFO("user requests system resume\n");
                resume();

#ifdef CONFIG_WIN32
                Sleep(RESUME_KEY_SEND_INTERVAL);
#else
                usleep(RESUME_KEY_SEND_INTERVAL * 1000);
#endif
            }
        }
    }

    maru_hwkey_event(event_type, keycode);
}

void do_mouse_event(int button_type, int event_type,
    int origin_x, int origin_y, int x, int y, int z)
{
    static int guest_x, guest_y;
//    static int pressing_x = -1, pressing_y = -1;
//    static int pressing_origin_x = -1, pressing_origin_y = -1;

    if (is_display_off()) {
        if (button_type == 0) {
            LOG_INFO("auto mouse release\n");
            // TODO:
            virtio_touchscreen_event(0, 0, 0, 0);

            return;
        } else {
            LOG_TRACE("reject mouse touch in display off : "
                    "button=%d, type=%d, x=%d, y=%d, z=%d\n",
                    button_type, event_type, x, y, z);
            return;
        }
    }

    LOG_TRACE("mouse event : button=%d, type=%d, "
        "host=(%d, %d), x=%d, y=%d, z=%d\n",
        button_type, event_type, origin_x, origin_y, x, y, z);

#if defined(CONFIG_JAVA_UI) && !defined(CONFIG_USE_SHM)
    /* draw multi-touch points */
    if (get_multi_touch_enable() != 0) {
        if (event_type == MOUSE_DOWN || event_type == MOUSE_DRAG) {
            update_finger_point(z, origin_x, origin_y, x, y);
        } else if (event_type == MOUSE_UP) {
            remove_finger_point(z);
        }

        maru_display_update();
    }
#endif

    /* single touch */
    switch(event_type) {
        case MOUSE_DOWN:
        case MOUSE_DRAG:
//          pressing_x = x;
//          pressing_y = y;
            guest_x = x;
            guest_y = y;
//            pressing_origin_x = origin_x;
//            pressing_origin_y = origin_y;

            virtio_touchscreen_event(x, y, z, 1);

            break;
        case MOUSE_UP:
            guest_x = x;
            guest_y = y;
//          pressing_x = pressing_y = -1;
//          pressing_origin_x = pressing_origin_y = -1;

            virtio_touchscreen_event(x, y, z, 0);

            break;
        case MOUSE_WHEELUP:
        case MOUSE_WHEELDOWN:
            if (is_emul_input_touch_enable() == true) {
                x -= guest_x;
                y -= guest_y;
                guest_x += x;
                guest_y += y;
            } else {
                guest_x = x;
                guest_y = y;
            }

            virtio_touchscreen_event(x, y, -z, event_type);

            break;
        case MOUSE_MOVE:
            guest_x = x;
            guest_y = y;

            if (x != 0) {
                qemu_input_queue_rel(NULL, INPUT_AXIS_X, x);
            }
            if (y != 0) {
                qemu_input_queue_rel(NULL, INPUT_AXIS_Y, y);
            }
            qemu_input_event_sync();

            break;
        case PS2_DOWN:
            qemu_input_queue_btn(NULL, INPUT_BUTTON_LEFT, 1);
            qemu_input_event_sync();

            break;
        case PS2_UP:
            qemu_input_queue_btn(NULL, INPUT_BUTTON_LEFT, 0);
            qemu_input_event_sync();

            break;
        default:
            LOG_SEVERE("undefined mouse event type passed : %d\n", event_type);
            break;
    }
}

void do_rotary_event(int32_t delta, int32_t type)
{
    LOG_TRACE("rotaty event: delta(%d), type(%d)\n", delta, type);
    maru_rotary_event(delta, type);
}

void do_qt_keyboard_key_event(int event_type, int keycode)
{
    if (KEY_PRESSED == event_type) {
        LOG_TRACE("key pressed: %d\n", keycode);
        virtio_keyboard_event(keycode);
    } else if (KEY_RELEASED == event_type) {
        LOG_TRACE("key released: %d\n", keycode);
        virtio_keyboard_event(keycode | 0x80);
    }
}
