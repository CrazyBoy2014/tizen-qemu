/*
 * Qt5 module for the virtual camera
 *
 * Copyright (c) 2015 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 * Jinhyung Jo <jinhyung.jo@samsung.com>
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
 * MA  02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 * with Qt5 QImage class
 */

#ifndef __MARU_CAMERA_IMAGE_H__
#define __MARU_CAMERA_IMAGE_H__

#ifdef __cplusplus
extern "C" {
#endif
void *imagemgr_create(void *parent);
int imagemgr_init(void *mgr, const char *path);
void imagemgr_reset(void *mgr);
void imagemgr_release(void *mgr);
void imagemgr_prepare(void *mgr);
bool imagemgr_is_init(void *mgr);

void imagemgr_set_resolution(void *mgr, int w, int h);
void *imagemgr_get_data(void *mgr);
void imagemgr_adjust_ctrl(void *mgr,
                          unsigned int ctrl_id,
                          int ctrl_value);
#ifdef __cplusplus
}
#endif

#endif /* __MARU_CAMERA_IMAGE_H__ */

