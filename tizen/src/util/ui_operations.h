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


#ifndef __UI_OPERATIONS_H__
#define __UI_OPERATIONS_H__

#define TIMEOUT_FOR_SHUTDOWN 10 /* seconds */

#ifdef __cplusplus
extern "C" {
#endif
void do_hw_key_event(int event_type, int keycode);
void do_mouse_event(int button_type, int event_type,
    int origin_x, int origin_y, int x, int y, int z);
void do_rotary_event(int delta, int type);
void do_qt_keyboard_key_event(int event_type, int keycode);
#ifdef __cplusplus
}
#endif
#endif // __UI_OPERATIONS_H___
