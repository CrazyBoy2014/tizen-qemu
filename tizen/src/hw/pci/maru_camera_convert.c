/*
 * Implementation of color conversion for MARU Virtual Camera device.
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

#include "qemu-common.h"
#include "maru_camera_convert.h"
#include "debug_ch.h"

MULTI_DEBUG_CHANNEL(tizen, camera);

static void UYVYToYUV420(unsigned char *bufsrc, unsigned char *bufdest,
                         uint32_t width, uint32_t height);
static void YVU420ToYUV420(unsigned char *bufsrc, unsigned char *bufdest,
                           uint32_t width, uint32_t height);
static void YUYVToYUV420(unsigned char *bufsrc, unsigned char *bufdest,
                         uint32_t width, uint32_t height);

static void yuyv_to_yuv420(const unsigned char *src, unsigned char *dest,
        uint32_t width, uint32_t height, uint32_t yvu);
static void rgb24_to_yuv420(const unsigned char *src, unsigned char *dest,
        uint32_t width, uint32_t height, uint32_t yvu);
static void rgb24_to_yuyv(unsigned char *src, unsigned char *dest,
        uint32_t width, uint32_t height);
static void yuv420_to_yvu420(unsigned char *src, unsigned char *dest,
        uint32_t width, uint32_t height);
static void yuv420_to_yuyv(unsigned char *src, unsigned char *dest,
        uint32_t width, uint32_t height);

/* Convert pixel format to YUV420 */
uint8_t convert_frame(uint32_t src_format, uint32_t dst_format,
                    uint32_t width, uint32_t height, size_t frame_size,
                    void *src_buf, void *dst_buf)
{
    switch (src_format) {
    case V4L2_PIX_FMT_YUV420:
        switch (dst_format) {
        case V4L2_PIX_FMT_YUV420:
            memcpy(dst_buf, (void *)src_buf, (size_t)frame_size);
            break;
        case V4L2_PIX_FMT_YVU420:
            yuv420_to_yvu420(src_buf, dst_buf, width, height);
            break;
        case V4L2_PIX_FMT_YUYV:
            yuv420_to_yuyv(src_buf, dst_buf, width, height);
            break;
        default:
            ERR("Cannot convert from the pixel format (%.4s)...\n",
                (const char *)&src_format);
            return 1;
        }
        break;
    case V4L2_PIX_FMT_YVU420:
        switch (dst_format) {
        case V4L2_PIX_FMT_YUV420:
            YVU420ToYUV420(src_buf, dst_buf, width, height);
            break;
        default:
            ERR("Cannot convert from the pixel format (%.4s)...\n",
                (const char *)&src_format);
            return 1;
        }
        break;
    case V4L2_PIX_FMT_YUYV:
        switch (dst_format) {
        case V4L2_PIX_FMT_YUV420:
            //YUYVToYUV420(src_buf, dst_buf, width, height);
            yuyv_to_yuv420(src_buf, dst_buf, width, height, 0);
            break;
        case V4L2_PIX_FMT_YVU420:
            yuyv_to_yuv420(src_buf, dst_buf, width, height, 1);
            break;
        case V4L2_PIX_FMT_YUYV:
            memcpy(dst_buf, (void *)src_buf, (size_t)frame_size);
            break;
        default:
            ERR("Cannot convert from the pixel format (%.4s)...\n",
                (const char *)&src_format);
            return 1;
        }
        break;
    case V4L2_PIX_FMT_UYVY: /* Mac default format */
        switch (dst_format) {
        case V4L2_PIX_FMT_YUV420:
            UYVYToYUV420(src_buf, dst_buf, width, height);
            break;
        default:
            ERR("Cannot convert from the pixel format (%.4s)...\n",
                (const char *)&src_format);
            return 1;
        }
        break;
   case V4L2_PIX_FMT_RGB24:
        switch (dst_format) {
        case V4L2_PIX_FMT_YUV420:
            rgb24_to_yuv420(src_buf, dst_buf, width, height, 0);
            break;
        case V4L2_PIX_FMT_YVU420:
            rgb24_to_yuv420(src_buf, dst_buf, width, height, 1);
            break;
        case V4L2_PIX_FMT_YUYV:
            rgb24_to_yuyv(src_buf, dst_buf, width, height);
            break;
        default:
            ERR("Cannot convert from the pixel format (%.4s)...\n",
                (const char *)&src_format);
            return 1;
        }
        break;
    default:
        ERR("Cannot convert from the pixel format (%.4s)...\n",
               (const char *)&src_format);
        return 1;
    }

    return 0;
}

static void UYVYToYUV420(unsigned char *bufsrc, unsigned char *bufdest,
                         uint32_t width, uint32_t height)
{
    uint32_t i, j;

    /* Source */
    unsigned char *ptrsrcy1, *ptrsrcy2;
    unsigned char *ptrsrcy3, *ptrsrcy4;
    unsigned char *ptrsrccb1;
    unsigned char *ptrsrccb3;
    unsigned char *ptrsrccr1;
    unsigned char *ptrsrccr3;
    uint32_t srcystride, srcccstride;

    ptrsrcy1  = bufsrc + 1;
    ptrsrcy2  = bufsrc + (width << 1) + 1;
    ptrsrcy3  = bufsrc + (width << 1) * 2 + 1;
    ptrsrcy4  = bufsrc + (width << 1) * 3 + 1;

    ptrsrccb1 = bufsrc;
    ptrsrccb3 = bufsrc + (width << 1) * 2;

    ptrsrccr1 = bufsrc + 2;
    ptrsrccr3 = bufsrc + (width << 1) * 2 + 2;

    srcystride  = (width << 1) * 3;
    srcccstride = (width << 1) * 3;

    /* Destination */
    unsigned char *ptrdesty1, *ptrdesty2;
    unsigned char *ptrdesty3, *ptrdesty4;
    unsigned char *ptrdestcb1, *ptrdestcb2;
    unsigned char *ptrdestcr1, *ptrdestcr2;
    uint32_t destystride, destccstride;

    ptrdesty1 = bufdest;
    ptrdesty2 = bufdest + width;
    ptrdesty3 = bufdest + width * 2;
    ptrdesty4 = bufdest + width * 3;

    ptrdestcb1 = bufdest + width * height;
    ptrdestcb2 = bufdest + width * height + (width >> 1);

    ptrdestcr1 = bufdest + width * height + ((width*height) >> 2);
    ptrdestcr2 = bufdest + width * height + ((width*height) >> 2)
                 + (width >> 1);

    destystride  = (width)*3;
    destccstride = (width>>1);

    for (j = 0; j < (height / 4); j++) {
        for (i = 0; i < (width / 2); i++) {
            (*ptrdesty1++) = (*ptrsrcy1);
            (*ptrdesty2++) = (*ptrsrcy2);
            (*ptrdesty3++) = (*ptrsrcy3);
            (*ptrdesty4++) = (*ptrsrcy4);

            ptrsrcy1 += 2;
            ptrsrcy2 += 2;
            ptrsrcy3 += 2;
            ptrsrcy4 += 2;

            (*ptrdesty1++) = (*ptrsrcy1);
            (*ptrdesty2++) = (*ptrsrcy2);
            (*ptrdesty3++) = (*ptrsrcy3);
            (*ptrdesty4++) = (*ptrsrcy4);

            ptrsrcy1 += 2;
            ptrsrcy2 += 2;
            ptrsrcy3 += 2;
            ptrsrcy4 += 2;

            (*ptrdestcb1++) = (*ptrsrccb1);
            (*ptrdestcb2++) = (*ptrsrccb3);

            ptrsrccb1 += 4;
            ptrsrccb3 += 4;

            (*ptrdestcr1++) = (*ptrsrccr1);
            (*ptrdestcr2++) = (*ptrsrccr3);

            ptrsrccr1 += 4;
            ptrsrccr3 += 4;

        }

        /* Update src pointers */
        ptrsrcy1  += srcystride;
        ptrsrcy2  += srcystride;
        ptrsrcy3  += srcystride;
        ptrsrcy4  += srcystride;

        ptrsrccb1 += srcccstride;
        ptrsrccb3 += srcccstride;

        ptrsrccr1 += srcccstride;
        ptrsrccr3 += srcccstride;

        /* Update dest pointers */
        ptrdesty1 += destystride;
        ptrdesty2 += destystride;
        ptrdesty3 += destystride;
        ptrdesty4 += destystride;

        ptrdestcb1 += destccstride;
        ptrdestcb2 += destccstride;

        ptrdestcr1 += destccstride;
        ptrdestcr2 += destccstride;
    }
}

static void YVU420ToYUV420(unsigned char *bufsrc, unsigned char *bufdest,
                           uint32_t width, uint32_t height)
{
    uint32_t i, j;

    /* Source*/
    unsigned char *ptrsrcy1, *ptrsrcy2;
    unsigned char *ptrsrcy3, *ptrsrcy4;
    unsigned char *ptrsrccb1, *ptrsrccb2;
    unsigned char *ptrsrccr1, *ptrsrccr2;
    uint32_t srcystride, srcccstride;

    ptrsrcy1 = bufsrc;
    ptrsrcy2 = bufsrc + width;
    ptrsrcy3 = bufsrc + width*2;
    ptrsrcy4 = bufsrc + width*3;

    ptrsrccr1 = bufsrc + width*height;
    ptrsrccr2 = bufsrc + width*height + (width>>1);

    ptrsrccb1 = bufsrc + width*height + ((width*height) >> 2);
    ptrsrccb2 = bufsrc + width*height + ((width*height) >> 2) + (width>>1);

    srcystride  = (width)*3;
    srcccstride = (width>>1);

    /* Destination */
    unsigned char *ptrdesty1, *ptrdesty2;
    unsigned char *ptrdesty3, *ptrdesty4;
    unsigned char *ptrdestcb1, *ptrdestcb2;
    unsigned char *ptrdestcr1, *ptrdestcr2;
    uint32_t destystride, destccstride;

    ptrdesty1 = bufdest;
    ptrdesty2 = bufdest + width;
    ptrdesty3 = bufdest + width * 2;
    ptrdesty4 = bufdest + width * 3;

    ptrdestcb1 = bufdest + width * height;
    ptrdestcb2 = bufdest + width * height + (width >> 1);

    ptrdestcr1 = bufdest + width * height + ((width*height) >> 2);
    ptrdestcr2 = bufdest + width * height + ((width*height) >> 2)
                 + (width >> 1);

    destystride  = (width)*3;
    destccstride = (width>>1);

    for (j = 0; j < (height / 4); j++) {
        for (i = 0; i < (width / 2); i++) {

            (*ptrdesty1++) = (*ptrsrcy1++);
            (*ptrdesty2++) = (*ptrsrcy2++);
            (*ptrdesty3++) = (*ptrsrcy3++);
            (*ptrdesty4++) = (*ptrsrcy4++);
            (*ptrdesty1++) = (*ptrsrcy1++);
            (*ptrdesty2++) = (*ptrsrcy2++);
            (*ptrdesty3++) = (*ptrsrcy3++);
            (*ptrdesty4++) = (*ptrsrcy4++);

            (*ptrdestcb1++) = (*ptrsrccb1++);
            (*ptrdestcr1++) = (*ptrsrccr1++);
            (*ptrdestcb2++) = (*ptrsrccb2++);
            (*ptrdestcr2++) = (*ptrsrccr2++);

        }

        /* Update src pointers */
        ptrsrcy1  += srcystride;
        ptrsrcy2  += srcystride;
        ptrsrcy3  += srcystride;
        ptrsrcy4  += srcystride;

        ptrsrccb1 += srcccstride;
        ptrsrccb2 += srcccstride;

        ptrsrccr1 += srcccstride;
        ptrsrccr2 += srcccstride;

        /* Update dest pointers */
        ptrdesty1 += destystride;
        ptrdesty2 += destystride;
        ptrdesty3 += destystride;
        ptrdesty4 += destystride;

        ptrdestcb1 += destccstride;
        ptrdestcb2 += destccstride;

        ptrdestcr1 += destccstride;
        ptrdestcr2 += destccstride;

    }

}

static void YUYVToYUV420(unsigned char *bufsrc, unsigned char *bufdest,
                         uint32_t width, uint32_t height)
{
    uint32_t i, j;

    /* Source*/
    unsigned char *ptrsrcy1, *ptrsrcy2;
    unsigned char *ptrsrcy3, *ptrsrcy4;
    unsigned char *ptrsrccb1;
    unsigned char *ptrsrccb3;
    unsigned char *ptrsrccr1;
    unsigned char *ptrsrccr3;
    uint32_t srcystride, srcccstride;

    ptrsrcy1  = bufsrc ;
    ptrsrcy2  = bufsrc + (width << 1);
    ptrsrcy3  = bufsrc + (width << 1) * 2;
    ptrsrcy4  = bufsrc + (width << 1) * 3;

    ptrsrccb1 = bufsrc + 1;
    ptrsrccb3 = bufsrc + (width << 1) * 2 + 1;

    ptrsrccr1 = bufsrc + 3;
    ptrsrccr3 = bufsrc + (width << 1) * 2 + 3;

    srcystride  = (width << 1) * 3;
    srcccstride = (width << 1) * 3;

    /* Destination */
    unsigned char *ptrdesty1, *ptrdesty2;
    unsigned char *ptrdesty3, *ptrdesty4;
    unsigned char *ptrdestcb1, *ptrdestcb2;
    unsigned char *ptrdestcr1, *ptrdestcr2;
    uint32_t destystride, destccstride;

    ptrdesty1 = bufdest;
    ptrdesty2 = bufdest + width;
    ptrdesty3 = bufdest + width * 2;
    ptrdesty4 = bufdest + width * 3;

    ptrdestcb1 = bufdest + width * height;
    ptrdestcb2 = bufdest + width * height + (width >> 1);

    ptrdestcr1 = bufdest + width * height + ((width * height) >> 2);
    ptrdestcr2 = bufdest + width * height + ((width * height) >> 2)
                 + (width >> 1);

    destystride  = width * 3;
    destccstride = (width >> 1);

    for (j = 0; j < (height / 4); j++) {
        for (i = 0; i < (width / 2); i++) {
            (*ptrdesty1++) = (*ptrsrcy1);
            (*ptrdesty2++) = (*ptrsrcy2);
            (*ptrdesty3++) = (*ptrsrcy3);
            (*ptrdesty4++) = (*ptrsrcy4);

            ptrsrcy1 += 2;
            ptrsrcy2 += 2;
            ptrsrcy3 += 2;
            ptrsrcy4 += 2;

            (*ptrdesty1++) = (*ptrsrcy1);
            (*ptrdesty2++) = (*ptrsrcy2);
            (*ptrdesty3++) = (*ptrsrcy3);
            (*ptrdesty4++) = (*ptrsrcy4);

            ptrsrcy1 += 2;
            ptrsrcy2 += 2;
            ptrsrcy3 += 2;
            ptrsrcy4 += 2;

            (*ptrdestcb1++) = (*ptrsrccb1);
            (*ptrdestcb2++) = (*ptrsrccb3);

            ptrsrccb1 += 4;
            ptrsrccb3 += 4;

            (*ptrdestcr1++) = (*ptrsrccr1);
            (*ptrdestcr2++) = (*ptrsrccr3);

            ptrsrccr1 += 4;
            ptrsrccr3 += 4;

        }

        /* Update src pointers */
        ptrsrcy1  += srcystride;
        ptrsrcy2  += srcystride;
        ptrsrcy3  += srcystride;
        ptrsrcy4  += srcystride;

        ptrsrccb1 += srcccstride;
        ptrsrccb3 += srcccstride;

        ptrsrccr1 += srcccstride;
        ptrsrccr3 += srcccstride;

        /* Update dest pointers */
        ptrdesty1 += destystride;
        ptrdesty2 += destystride;
        ptrdesty3 += destystride;
        ptrdesty4 += destystride;

        ptrdestcb1 += destccstride;
        ptrdestcb2 += destccstride;

        ptrdestcr1 += destccstride;
        ptrdestcr2 += destccstride;
    }
}

static void yuyv_to_yuv420(const unsigned char *src, unsigned char *dest,
                           uint32_t width, uint32_t height, uint32_t yvu)
{
    uint32_t i, j;
    const unsigned char *src1;
    unsigned char *udest, *vdest;

    /* copy the Y values */
    src1 = src;
    for (i = 0; i < height; i++) {
        for (j = 0; j < width; j += 2) {
            *dest++ = src1[0];
            *dest++ = src1[2];
            src1 += 4;
        }
    }

    /* copy the U and V values */
    src++;              /* point to V */
    src1 = src + width * 2;     /* next line */
    if (yvu) {
        vdest = dest;
        udest = dest + width * height / 4;
    } else {
        udest = dest;
        vdest = dest + width * height / 4;
    }
    for (i = 0; i < height; i += 2) {
        for (j = 0; j < width; j += 2) {
            *udest++ = ((int) src[0] + src1[0]) / 2;    /* U */
            *vdest++ = ((int) src[2] + src1[2]) / 2;    /* V */
            src += 4;
            src1 += 4;
        }
        src = src1;
        src1 += width * 2;
    }
}

#define RGB2Y(r, g, b, y)   \
    (y) = ((8453 * (r) + 16594 * (g) + 3223 * (b) + 524288) >> 15)

#define RGB2UV(r, g, b, u, v)   \
    do {    \
        (u) = ((-4878 * (r) - 9578 * (g) + 14456 * (b) + 4210688) >> 15);   \
        (v) = ((14456 * (r) - 12105 * (g) - 2351 * (b) + 4210688) >> 15);   \
    } while (0)

#define CLIP(color) \
    (unsigned char)(((color) > 0xFF) ? 0xff : (((color) < 0) ? 0 : (color)))

static void rgb24_to_yuv420(const unsigned char *src, unsigned char *dest,
                            uint32_t width, uint32_t height, uint32_t yvu)
{
    uint32_t x, y;
    uint32_t halfWidth;
    uint8_t *yplane, *uplane, *vplane;
    uint8_t *yline, *uline, *vline;
    const uint8_t *rgbIndex;

    halfWidth = width >> 1;
    yplane = dest;

    if (yvu) {
        vplane = dest + width * height;
        uplane = vplane + ((width * height) >> 2);
    } else {
        uplane = dest + width * height;
        vplane = uplane + ((width * height) >> 2);
    }

    for (y = 0; y < height; y++) {
        yline = yplane + (y * width);
        uline = uplane + ((y >> 1) * halfWidth);
        vline = vplane + ((y >> 1) * halfWidth);

        rgbIndex = src + (width * (height - 1 - y) * 3);
        for (x = 0; x < (int)width; x+=2) {
            RGB2Y(rgbIndex[2], rgbIndex[1], rgbIndex[0], *yline++);
            rgbIndex += 3;
            RGB2Y(rgbIndex[2], rgbIndex[1], rgbIndex[0], *yline++);
            RGB2UV(rgbIndex[2], rgbIndex[1], rgbIndex[0], *uline++, *vline++);
            rgbIndex += 3;
        }
    }
}

static void rgb24_to_yuyv(unsigned char *src, unsigned char *dest,
                          uint32_t width, uint32_t height)
{
    uint32_t i, j;
    uint8_t *ptr;

    for (i = 0; i < height; i++) {
        ptr = src + (width * (height - 1 - i) * 3);
        for (j = 0; j < width; j += 2) {
            /* y */
            *dest++ = CLIP(0.299 * (ptr[2] - 128) +
                           0.587 * (ptr[1] - 128) +
                           0.114 * (ptr[0] - 128) + 128);
            /* u */
            *dest++ = CLIP(((-0.147 * (ptr[2] - 128) -
                           0.289 * (ptr[1] - 128) +
                           0.436 * (ptr[0] - 128) + 128) +
                           (-0.147 * (ptr[5] - 128) -
                           0.289 * (ptr[4] - 128) +
                           0.436 * (ptr[3] - 128) + 128)) / 2);
            /* y1 */
            *dest++ = CLIP(0.299 * (ptr[5] - 128) +
                           0.587 * (ptr[4] - 128) +
                           0.114 * (ptr[3] - 128) + 128);
            /* v */
            *dest++ = CLIP(((0.615 * (ptr[2] - 128) -
                           0.515 * (ptr[1] - 128) -
                           0.100 * (ptr[0] - 128) + 128) +
                           (0.615 * (ptr[5] - 128) -
                           0.515 * (ptr[4] - 128) -
                           0.100 * (ptr[3] - 128) + 128)) / 2);
            ptr += 6;
        }
    }
}

static void yuv420_to_yvu420(unsigned char *src, unsigned char *dest,
                             uint32_t width, uint32_t height)
{
    unsigned char *psrc_y, *pdst_y;
    unsigned char *psrc_u, *pdst_u;
    unsigned char *psrc_v, *pdst_v;

    psrc_y = src;
    psrc_u = psrc_y + (width * height);
    psrc_v = psrc_u + (width * height / 4);

    pdst_y = dest;
    pdst_v = pdst_y + (width * height);
    pdst_u = pdst_v + (width * height / 4);

    memcpy(pdst_y, psrc_y, width * height);
    memcpy(pdst_v, psrc_v, width * height / 4);
    memcpy(pdst_u, psrc_u, width * height / 4);
}

static void yuv420_to_yuyv(unsigned char *src, unsigned char *dest,
                           uint32_t width, uint32_t height)
{
    unsigned char *py;
    unsigned char *pu;
    unsigned char *pv;

    uint32_t linesize = width * 2;
    uint32_t uvlinesize = width / 2;
    uint32_t offset = 0;
    uint32_t offset1 = 0;
    uint32_t offsety = 0;
    uint32_t offsety1 = 0;
    uint32_t offsetuv = 0;
    uint32_t h = 0;
    uint32_t w = 0;
    uint32_t wy = 0;
    uint32_t huv = 0;
    uint32_t wuv = 0;

    py = src;
    pu = py + (width * height);
    pv = pu + (width * height / 4);

    for (h = 0; h < height; h += 2) {
        wy = 0;
        wuv = 0;
        offset = h * linesize;
        offset1 = (h + 1) * linesize;
        offsety = h * width;
        offsety1 = (h + 1) * width;
        offsetuv = huv * uvlinesize;

        for (w = 0; w < linesize; w += 4) {
            /* y00 */
            dest[w + offset] = py[wy + offsety];
            /* u0 */
            dest[(w + 1) + offset] = pu[wuv + offsetuv];
            /* y01 */
            dest[(w + 2) + offset] = py[(wy + 1) + offsety];
            /* v0 */
            dest[(w + 3) + offset] = pv[wuv + offsetuv];

            /* y10 */
            dest[w + offset1] = py[wy + offsety1];
            /* u0 */
            dest[(w + 1) + offset1] = pu[wuv + offsetuv];
            /* y11 */
            dest[(w + 2) + offset1] = py[(wy + 1) + offsety1];
            /* v0 */
            dest[(w + 3) + offset1] = pv[wuv + offsetuv];

            wuv++;
            wy += 2;
        }
        huv++;
    }
}
