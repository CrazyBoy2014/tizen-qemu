/*
 * Convert header of MARU Virtual Camera device.
 *
 * Copyright (c) 2011 - 2013 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 * Jun Tian <jun.j.tian@intel.com>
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
 */

#ifndef _MARU_CAMERA_CONVERT_H_
#define _MARU_CAMERA_CONVERT_H_

uint32_t get_bytesperline(uint32_t pixfmt, uint32_t width);

uint32_t get_sizeimage(uint32_t pixfmt, uint32_t width, uint32_t height);

uint8_t convert_frame(uint32_t src_format, uint32_t dst_format,
                      uint32_t width, uint32_t height, size_t frame_size,
                      void *src_buf, void *dst_buf, bool reverse);

#endif /* _MARU_CAMERA_CONVERT_H_ */
