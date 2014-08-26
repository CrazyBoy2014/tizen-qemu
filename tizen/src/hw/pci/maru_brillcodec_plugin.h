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
    void *data_buffer;
    size_t len_data_buffer;
    size_t picture_buffer_offset;

    AVFrame *frame;
    enum AVPixelFormat pix_fmt;
} DataContainer;

typedef struct DataHandler {
    void (*get_data)(void *dst, void *src, size_t size);
    void (*release)(void *opaque);
} DataHandler;

typedef struct CodecPlugin {
    enum PixelFormat    pix_fmt;
    bool                (*setup)(AVCodecContext *, int , int);
    int                 (*get_buffer)(struct AVCodecContext *, AVFrame *);
    void                (*release_buffer)(struct AVCodecContext *, AVFrame *);
    DataHandler         *video_decode_data_handler;
} CodecPlugin;

#endif //__MARU_BRILLCODEC_PLUGIN_H__
