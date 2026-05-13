#include "qemu/osdep.h"
#include <pixman.h>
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


#include "ui/qemu-pixman.h"
#include "maru_camera_image.h"

#define VCSWIMAGE_MAX_BUF 20

typedef struct VCSWImage {
    void *parent;
    bool is_init;
    uint32_t width;
    uint32_t height;
    uint32_t idx;

    pixman_image_t *srcs[VCSWIMAGE_MAX_BUF];
    pixman_image_t *dsts[VCSWIMAGE_MAX_BUF];
} VCSWImage;

void *imagemgr_create(void *parent)
{
    VCSWImage *swimage = g_new0(VCSWImage, 1);
    swimage->parent = parent;

    return (void *)swimage;
}

int imagemgr_init(void *mgr, const char *inPath)
{
    return 1;
}

void imagemgr_reset(void *mgr)
{
}

void imagemgr_release(void *mgr)
{
    int i;
    VCSWImage *swimage = (VCSWImage *)mgr;

    for (i = 0; i < VCSWIMAGE_MAX_BUF; i++) {
        if (swimage->srcs[i]) {
            pixman_image_unref(swimage->srcs[i]);
        }
        if (swimage->dsts[i]) {
            pixman_image_unref(swimage->dsts[i]);
        }
    }
    g_free(swimage);
    swimage = NULL;
}

void imagemgr_prepare(void *mgr)
{
    int i, val;
    time_t t;
    pixman_color_t color;
    VCSWImage *swimage = (VCSWImage *)mgr;

    srand((unsigned) time(&t));

    for (i = 0; i < VCSWIMAGE_MAX_BUF; i++) {
        val = rand();

        switch (val % 3) {
        case 0:
            color.alpha = 0x0000;
            color.red = (val % 256) << 8;
            color.green = 0x0000;
            color.blue = 0x0000;
            break;
        case 1:
            color.alpha = 0x0000;
            color.red = 0x0000;
            color.green = (val % 256) << 8;
            color.blue = 0x0000;
            break;
        case 2:
            color.alpha = 0x0000;
            color.red = 0x0000;
            color.green = 0x0000;
            color.blue = (val % 256) << 8;
            break;
        default:
            /* error */
            break;
        }

        if (swimage->srcs[i]) {
            pixman_image_unref(swimage->srcs[i]);
        }
        swimage->srcs[i] = pixman_image_create_solid_fill(&color);
    }

}

bool imagemgr_is_init(void *mgr)
{
    VCSWImage *swimage = (VCSWImage *)mgr;
    return swimage->is_init;
}

void imagemgr_set_resolution(void *mgr, int w, int h)
{
    int i;
    VCSWImage *swimage = (VCSWImage *)mgr;

    if (w == swimage->width && h == swimage->height) {
        return;
    } else {
        swimage->width = w;
        swimage->height = h;
    }

    for (i = 0; i < VCSWIMAGE_MAX_BUF; i++) {
        if (swimage->dsts[i]) {
            pixman_image_unref(swimage->dsts[i]);
        }
        swimage->dsts[i] = pixman_image_create_bits(PIXMAN_r8g8b8,
                                                    w, h, NULL, w * 3);
        pixman_image_composite(PIXMAN_OP_SRC,
                               swimage->srcs[i], NULL, swimage->dsts[i],
                               0, 0, 0, 0, 0, 0, w, h);
    }
}

void *imagemgr_get_data(void *mgr)
{
    void *buf = NULL;
    VCSWImage *swimage = (VCSWImage *)mgr;

    buf = pixman_image_get_data(swimage->dsts[swimage->idx++]);
    if (swimage->idx == VCSWIMAGE_MAX_BUF) {
        swimage->idx = 0;
    }

    return buf;
}

void imagemgr_adjust_ctrl(void *mgr,
                          unsigned int ctrl_id,
                          int ctrl_value)
{
}
