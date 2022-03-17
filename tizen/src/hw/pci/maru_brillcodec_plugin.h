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

#ifndef LIBAVCODEC_VERSION_CHECK
#define LIBAVCODEC_VERSION_CHECK   (LIBAVCODEC_VERSION_MAJOR < 55)
#endif

#ifndef LIBAVUTIL_VERSION_CHECK
#define LIBAVUTIL_VERSION_CHECK   (LIBAVUTIL_VERSION_MAJOR < 53)
#endif

extern void *get_plugin_context(AVCodecContext *avctx);
extern void set_plugin_context(AVCodecContext *avctx, void *plugin_context);

typedef struct CodecPlugin {
    char const          *name;
    enum AVPixelFormat    pix_fmt;
    enum AVPixelFormat    output_pix_fmt;
    bool                (*probe)(void);
    void                *(*setup)(AVCodecContext *, int , int);
    void                (*cleanup)(void *);
    int                 (*get_buffer)(struct AVCodecContext *, AVFrame *);
#if LIBAVCODEC_VERSION_CHECK
    void                (*release_buffer)(struct AVCodecContext *, AVFrame *);
#endif
    void                (*get_picture)(void *dst, void *src);
} CodecPlugin;

#define NUM_PLUGINS     2

#ifdef CONFIG_VAAPI
extern CodecPlugin vaapi_plugin;
#endif
#ifdef CONFIG_DXVA2
extern CodecPlugin dxva_plugin;
#endif

static inline CodecPlugin *probe_plugin(void) {
    CodecPlugin *plugins[NUM_PLUGINS] = { NULL, };
    int i = 0;

#if defined(CONFIG_VAAPI)
    {
        plugins[i++] = &vaapi_plugin;
    }
#endif
#if defined(CONFIG_DXVA2)
    {
        plugins[i++] = &dxva_plugin;
    }
#endif

    for (i = 0; i < NUM_PLUGINS; ++i) {
        if (plugins[i] && plugins[i]->probe && plugins[i]->probe()) {
            return plugins[i];
        }
    }

    return NULL;
}

#if 0 //AV hwaccel deprecated
static inline bool check_av_hw_accel(enum AVCodecID id)
{
    AVHWAccel *av_hw = NULL;
    bool is_exist = false;

    av_hw = av_hwaccel_next(NULL);
    while(av_hw) {
        if (av_hw->id == id) {
            is_exist = true;
            break;
        }
        av_hw = av_hwaccel_next(av_hw);
    }

    return is_exist;
}
#endif //0 
#endif //__MARU_BRILLCODEC_PLUGIN_H__
