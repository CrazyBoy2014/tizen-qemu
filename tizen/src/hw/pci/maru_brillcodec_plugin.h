/*
 * Virtual Codec device
 *
 * Copyright (c) 2014 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  SeokYeon Hwang <syeon.hwang@samsung.com>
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

#ifndef __MARU_BRILLCODEC_PLUGIN_H__
#define __MARU_BRILLCODEC_PLUGIN_H__

#include "libavcodec/avcodec.h"

#include "stdbool.h"

#define OFFSET_PICTURE_BUFFER (0x100)

typedef struct DataContainer {
    size_t picture_buffer_offset;
    uint32_t len;
    uint32_t got_picture;
    AVCodecContext *avctx;
    AVFrame *frame;
} DataContainer;

typedef struct DataHandler {
    void (*get_data)(void *dst, void *src, size_t size);
    void (*release)(void *opaque);
} DataHandler;

typedef struct CodecPlugin {
    enum PixelFormat    pix_fmt;
    enum PixelFormat    output_pix_fmt;
    bool                (*setup)(AVCodecContext *, int , int);
    int                 (*get_buffer)(struct AVCodecContext *, AVFrame *);
    void                (*release_buffer)(struct AVCodecContext *, AVFrame *);
    void                (*get_picture)(void *dst, void *src);
} CodecPlugin;

struct video_data {
    int32_t width;
    int32_t height;
    int32_t fps_n;
    int32_t fps_d;
    int32_t par_n;
    int32_t par_d;
    int32_t pix_fmt;
    int32_t bpp;
    int32_t ticks_per_frame;
};

static inline void fill_video_data(const AVCodecContext *avctx,
                                    struct video_data *video)
{
    memset(video, 0x00, sizeof(struct video_data));

    video->width = avctx->width;
    video->height = avctx->height;
    video->fps_n = avctx->time_base.num;
    video->fps_d = avctx->time_base.den;
    video->pix_fmt = avctx->pix_fmt;
    video->par_n = avctx->sample_aspect_ratio.num;
    video->par_d = avctx->sample_aspect_ratio.den;
    video->bpp = avctx->bits_per_coded_sample;
    video->ticks_per_frame = avctx->ticks_per_frame;
}

#endif //__MARU_BRILLCODEC_PLUGIN_H__
