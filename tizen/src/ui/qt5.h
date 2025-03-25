/*
 * QT5 display driver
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
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

#ifndef __QT5_H__
#define __QT5_H__

#include <stdbool.h>

#include "qemu/osdep.h"
#include "sysemu/sysemu.h"
#include "qt5_supplement.h"

void maru_early_qt5_display_init(enum maru_display_type);
void maru_qt5_display_init(DisplayState *ds, int full_screen);
void maru_qt5_display_fini(void);

void set_display_pixel_density(int dpi);
int get_display_pixel_density(void);

void maru_qt5_set_force_legacy(bool isLegacy);

#endif // __QT5_H__
