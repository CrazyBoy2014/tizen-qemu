/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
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
 * MA 02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

#ifndef __QT5_INTERNAL_H__
#define __QT5_INTERNAL_H__

#include <stdint.h>

// TODO: This probably should not be included directly.
#include "config-host.h"

#ifdef __cplusplus
extern "C" {
#endif

enum maru_display_type {
    MARU_DISPLAY_TYPE_ONSCREEN,
    MARU_DISPLAY_TYPE_OFFSCREEN,
#ifdef CONFIG_OPENGL
    MARU_DISPLAY_TYPE_GL,
#endif
};

void qt5_graphic_hw_invalidate(void);
void qt5_graphic_hw_update(void);
int qt5_graphic_hw_display(void);
void qt5_early_prepare(enum maru_display_type);
void qt5_prepare(void);
void qt5_destroy(void);

void qt5_update_internal(void *data, int width, int height);
void qt5_switch_internal(void);
void qt5_refresh_internal(void);

const char* qt5_get_version(void);

void qt5_set_force_legacy(bool isLegacy);

#ifdef CONFIG_OPENGL
void qt5_gl_init_items(void);
// void qt5_gl_destroy_items(void);
uint32_t qt5_gl_refresh_internal(uint32_t tex, uint32_t width, uint32_t height, uint64_t gen, bool *should_free);
void *qt5_gl_create_context_internal(int major, int minor);
void qt5_gl_destroy_context_internal(void *);
int qt5_gl_make_context_current_internal(void *_ctx);
void *qt5_gl_get_current_context_internal(void);
void qt5_gl_display_force_redraw(void);
#endif

#ifdef __cplusplus
}
#endif

#endif // __QT5_INTERNAL_H__
