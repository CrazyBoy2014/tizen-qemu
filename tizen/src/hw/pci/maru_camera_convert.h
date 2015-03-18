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

#define MAKEFOURCC(a, b, c, d) \
    (((uint32_t)(a) << 0) | \
     ((uint32_t)(b) << 8) | \
     ((uint32_t)(c) << 16) | \
     ((uint32_t)(d) << 24))

/* 16  RGB-5-5-5     */
#define V4L2_PIX_FMT_RGB555  MAKEFOURCC('R', 'G', 'B', 'O')
/* 16  RGB-5-6-5     */
#define V4L2_PIX_FMT_RGB565  MAKEFOURCC('R', 'G', 'B', 'P')
/* 16  RGB-5-5-5 BE  */
#define V4L2_PIX_FMT_RGB555X MAKEFOURCC('R', 'G', 'B', 'Q')
/* 16  RGB-5-6-5 BE  */
#define V4L2_PIX_FMT_RGB565X MAKEFOURCC('R', 'G', 'B', 'R')
/* 24  BGR-8-8-8     */
#define V4L2_PIX_FMT_BGR24   MAKEFOURCC('B', 'G', 'R', '3')
/* 24  RGB-8-8-8     */
#define V4L2_PIX_FMT_RGB24   MAKEFOURCC('R', 'G', 'B', '3')
/* 32  BGR-8-8-8-8   */
#define V4L2_PIX_FMT_BGR32   MAKEFOURCC('B', 'G', 'R', '4')
/* 32  RGB-8-8-8-8   */
#define V4L2_PIX_FMT_RGB32   MAKEFOURCC('R', 'G', 'B', '4')
/*  9  YVU 4:1:0     */
#define V4L2_PIX_FMT_YVU410  MAKEFOURCC('Y', 'V', 'U', '9')
/* 12  YVU 4:2:0     */
#define V4L2_PIX_FMT_YVU420  MAKEFOURCC('Y', 'V', '1', '2')
/* 16  YUV 4:2:2     */
#define V4L2_PIX_FMT_YUYV    MAKEFOURCC('Y', 'U', 'Y', 'V')
/* 16  YUV 4:2:2     */
#define V4L2_PIX_FMT_UYVY    MAKEFOURCC('U', 'Y', 'V', 'Y')
/* 16  YVU422 planar */
#define V4L2_PIX_FMT_YUV422P MAKEFOURCC('4', '2', '2', 'P')
/* 16  YVU411 planar */
#define V4L2_PIX_FMT_YUV411P MAKEFOURCC('4', '1', '1', 'P')
/* 12  YUV 4:1:1     */
#define V4L2_PIX_FMT_Y41P    MAKEFOURCC('Y', '4', '1', 'P')
/* 16  xxxxyyyy uuuuvvvv */
#define V4L2_PIX_FMT_YUV444  MAKEFOURCC('Y', '4', '4', '4')
/* 16  YUV-5-5-5     */
#define V4L2_PIX_FMT_YUV555  MAKEFOURCC('Y', 'U', 'V', 'O')
/* 16  YUV-5-6-5     */
#define V4L2_PIX_FMT_YUV565  MAKEFOURCC('Y', 'U', 'V', 'P')
/* 32  YUV-8-8-8-8   */
#define V4L2_PIX_FMT_YUV32   MAKEFOURCC('Y', 'U', 'V', '4')
/*  9  YUV 4:1:0     */
#define V4L2_PIX_FMT_YUV410  MAKEFOURCC('Y', 'U', 'V', '9')
/* 12  YUV 4:2:0     */
#define V4L2_PIX_FMT_YUV420  MAKEFOURCC('Y', 'U', '1', '2')
/* 16  YUV 4:2:2     */
#define V4L2_PIX_FMT_YYUV    MAKEFOURCC('Y', 'Y', 'U', 'V')

/* V4L2 defines copy from videodev2.h */
#define V4L2_CTRL_FLAG_SLIDER       0x0020

#define V4L2_CTRL_CLASS_USER        0x00980000
#define V4L2_CID_BASE               (V4L2_CTRL_CLASS_USER | 0x900)
#define V4L2_CID_BRIGHTNESS         (V4L2_CID_BASE + 0)
#define V4L2_CID_CONTRAST           (V4L2_CID_BASE + 1)
#define V4L2_CID_SATURATION         (V4L2_CID_BASE + 2)
#define V4L2_CID_SHARPNESS          (V4L2_CID_BASE + 27)

inline uint32_t get_bytesperline(uint32_t pixfmt, uint32_t width)
{
    uint32_t bytesperline;

    switch (pixfmt) {
    case V4L2_PIX_FMT_YUV420:
    case V4L2_PIX_FMT_YVU420:
        bytesperline = (width * 12) >> 3;
        break;
    case V4L2_PIX_FMT_YUYV:
    default:
        bytesperline = width * 2;
        break;
    }

    return bytesperline;
}

inline uint32_t get_sizeimage(uint32_t pixfmt, uint32_t width, uint32_t height)
{
    return get_bytesperline(pixfmt, width) * height;
}

uint8_t convert_frame(uint32_t src_format, uint32_t dst_format,
                      uint32_t width, uint32_t height, size_t frame_size,
                      void *src_buf, void *dst_buf)

#endif /* _MARU_CAMERA_CONVERT_H_ */
