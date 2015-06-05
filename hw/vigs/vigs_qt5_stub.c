/*
 * vigs stub
 *
 * Copyright (c) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Kitae Kim <kt920.kim@samsung.com>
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
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

/*
 * This is just a temporary implemention to fix compilation errors
 * in case of "disable-qt" configuration. We should consider it later.
 */

#include "emulator_common.h"
#include "vigs_qt5.h"

uint32_t qt5_window_width = 0;
uint32_t qt5_window_height = 0;
int qt5_window_angle = 0;

/* mutlitouch data */
float *qt5_mt_points = NULL;
int qt5_mt_count = 0;
const void *qt5_mt_pixels = NULL;
int qt5_mt_width = 0;
int qt5_mt_height = 0;

bool vigs_qt5_onscreen_enabled(void)
{
    return false;
}

void *vigs_qt5_display(void)
{
    return NULL;
}

void *vigs_qt5_gl_context_create(bool is_gl2)
{
    return NULL;
}

void vigs_qt5_register_capture_request_listener(void *listener,
                                                void (*handler)(void *))
{
    return;
}

void vigs_qt5_unregister_capture_request_listener(void *listener)
{
    return;
}

void vigs_qt5_process_captured(bool captured, void *pixels,
                               int width, int height)
{
    return;
}
