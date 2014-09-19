/*
 * VA-API plugin for virtual codec device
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
 * Refer to VLC.
 *
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "glib.h"
#include "libavcodec/avcodec.h"
#include "libavcodec/vaapi.h"
#include "libavutil/pixdesc.h"
#include "libavutil/imgutils.h"
#include "va/va.h"
#include "va/va_x11.h"
#include "dlfcn.h"

#include "maru_brillcodec_plugin.h"

#define SURFACE_COUNT   4

typedef struct VAPluginContext {
    VAContextID context_id;
    VASurfaceID surface_id[SURFACE_COUNT];
    bool surface_is_occupied[SURFACE_COUNT];

    VAImage image;
    bool is_supports_derive;
} VAPluginContext;

static void *va_display;
static int major_version, minor_version;

// FIXME
static VAPluginContext *va_ctx = &(VAPluginContext) {};


// fuction pointers to VAAPI
VADisplay (*_vaGetDisplay)(Display *);
VAStatus (*_vaInitialize)(VADisplay, int *, int *);
int (*_vaMaxNumProfiles)(VADisplay);
VAStatus (*_vaQueryConfigProfiles)(VADisplay, VAProfile *, int *);
VAStatus (*_vaGetConfigAttributes)(VADisplay, VAProfile, VAEntrypoint, VAConfigAttrib *, int);
VAStatus (*_vaCreateConfig)(VADisplay, VAProfile, VAEntrypoint, VAConfigAttrib *, int, VAConfigID *);

void (*_vaCreateSurfaces)(void);
// for VAAPI version >= 0.34
typedef VAStatus (*_vaCreateSurfaces8)(VADisplay, unsigned int, unsigned int, unsigned int, VASurfaceID *,
            unsigned int, VASurfaceAttrib *, unsigned int);
// for VAAPI version < 0.34
typedef VAStatus (*_vaCreateSurfaces6)(VADisplay, int, int, int, int, VASurfaceID *);

VAStatus (*_vaCreateContext)(VADisplay, VAConfigID, int, int, int, VASurfaceID *, int, VAContextID *);
int (*_vaMaxNumImageFormats)(VADisplay dpy);
VAStatus (*_vaQueryImageFormats)(VADisplay, VAImageFormat *, int *);
VAStatus (*_vaDeriveImage)(VADisplay, VASurfaceID, VAImage *);
VAStatus (*_vaCreateImage)(VADisplay, VAImageFormat *, int, int, VAImage *);
VAStatus (*_vaDestroyImage)(VADisplay, VAImageID);

void (*_vaSyncSurface)(void);
// for VAAPI version >= 0.31
typedef VAStatus (*_vaSyncSurface2)(VADisplay, VASurfaceID);
// for VAAPI version < 0.31
typedef VAStatus (*_vaSyncSurface3)(VADisplay, VAContextID, VASurfaceID);

VAStatus (*_vaGetImage)(VADisplay, VASurfaceID, int, int, unsigned int, unsigned int, VAImageID);
VAStatus (*_vaMapBuffer)(VADisplay, VABufferID, void **);
VAStatus (*_vaUnmapBuffer)(VADisplay, VABufferID);

static bool initialize(void)
{
    if (!va_display) {
        Display *display = XOpenDisplay(NULL);
        if (!display)
        {
            printf("Could not connect to x server\n");
            return false;
        }

        va_display = _vaGetDisplay(display);
        if (!va_display)
        {
            printf("Could not get a VAAPI device\n");
            return false;
        }

        if (_vaInitialize(va_display, &major_version, &minor_version))
        {
            va_display = NULL;
            printf("Failed to initialize the VAAPI device\n");
            return false;
        }
    }

    return true;
}

static bool probe(void)
{
    void *handle = dlopen("libva-x11.so", RTLD_NOW);
    if (!handle) {
        goto error;
    }

    _vaGetDisplay = dlsym(handle, "vaGetDisplay");
    if (!_vaGetDisplay) {
        goto error;
    }

    handle = dlopen("libva.so", RTLD_NOW);
    if (!handle) {
        goto error;
    }

    _vaInitialize = dlsym(handle, "vaInitialize");
    if (!_vaInitialize) {
        goto error;
    }

    _vaMaxNumProfiles = dlsym(handle, "vaMaxNumProfiles");
    if (!_vaMaxNumProfiles) {
        goto error;
    }

    _vaQueryConfigProfiles = dlsym(handle, "vaQueryConfigProfiles");
    if (!_vaQueryConfigProfiles) {
        goto error;
    }

    _vaGetConfigAttributes = dlsym(handle, "vaGetConfigAttributes");
    if (!_vaGetConfigAttributes) {
        goto error;
    }

    _vaCreateConfig = dlsym(handle, "vaCreateConfig");
    if (!_vaCreateConfig) {
        goto error;
    }

    _vaCreateSurfaces = dlsym(handle, "vaCreateSurfaces");
    if (!_vaCreateSurfaces) {
        goto error;
    }

    _vaCreateContext = dlsym(handle, "vaCreateContext");
    if (!_vaCreateContext) {
        goto error;
    }
    _vaMaxNumImageFormats = dlsym(handle, "vaMaxNumImageFormats");
    if (!_vaMaxNumImageFormats) {
        goto error;
    }

    _vaQueryImageFormats = dlsym(handle, "vaQueryImageFormats");
    if (!_vaQueryImageFormats) {
        goto error;
    }

    _vaDeriveImage = dlsym(handle, "vaDeriveImage");
    if (!_vaDeriveImage) {
        goto error;
    }

    _vaCreateImage = dlsym(handle, "vaCreateImage");
    if (!_vaCreateImage) {
        goto error;
    }

    _vaDestroyImage = dlsym(handle, "vaDestroyImage");
    if (!_vaDestroyImage) {
        goto error;
    }

    _vaSyncSurface = dlsym(handle, "vaSyncSurface");
    if (!_vaSyncSurface) {
        goto error;
    }

    _vaGetImage = dlsym(handle, "vaGetImage");
    if (!_vaGetImage) {
        goto error;
    }

    _vaMapBuffer = dlsym(handle, "vaMapBuffer");
    if (!_vaMapBuffer) {
        goto error;
    }

    _vaUnmapBuffer = dlsym(handle, "vaUnmapBuffer");
    if (!_vaGetImage) {
        goto error;
    }

    // we initialize vaapi now for sure...
    if (!initialize()) {
        printf("Can not initialize VA-API\n");
        return false;
    }

    return true;

error:
    printf("plugin load failed : %s\n", dlerror());

    return false;
}

static int create_surfaces(AVCodecContext *ctx, int width, int height, VAProfile profile)
{
    assert(width > 0 && height > 0);

    VAConfigID config_id;

    /* Create a VA configuration */
    VAConfigAttrib attrib;
    memset(&attrib, 0, sizeof(attrib));
    attrib.type = VAConfigAttribRTFormat;
    if (_vaGetConfigAttributes(va_display,
                               profile, VAEntrypointVLD, &attrib, 1)) {
        goto error;
    }

    /* Not sure what to do if not, I don't have a way to test */
    if ((attrib.value & VA_RT_FORMAT_YUV420) == 0)
        goto error;

    if (_vaCreateConfig(va_display,
                        profile, VAEntrypointVLD, &attrib, 1, &config_id)) {
        goto error;
    }

    /* Create surfaces */
    if (major_version > 0 || minor_version >= 34) {
        if (((_vaCreateSurfaces8)_vaCreateSurfaces)(va_display, VA_RT_FORMAT_YUV420, width, height,
                    va_ctx->surface_id, SURFACE_COUNT, NULL, 0)) {
            goto error;
        }
    } else {
        if (((_vaCreateSurfaces6)_vaCreateSurfaces)(va_display, width, height, VA_RT_FORMAT_YUV420,
                    SURFACE_COUNT, va_ctx->surface_id)) {
            goto error;
        }
    }

    va_ctx->context_id = VA_INVALID_ID;
    /* Create a context */
    if (_vaCreateContext(va_display, config_id,
                         width, height, VA_PROGRESSIVE,
                         va_ctx->surface_id, SURFACE_COUNT, &va_ctx->context_id)) {
        goto error;
    }

    int fmt_count = _vaMaxNumImageFormats(va_display);
    VAImageFormat *p_fmt = g_malloc0_n(fmt_count, sizeof(*p_fmt));
    if (!p_fmt) {
        goto error;
    }

    if (_vaQueryImageFormats(va_display, p_fmt, &fmt_count)) {
        g_free(p_fmt);
        goto error;
    }

    VAImage test_image;
    if (_vaDeriveImage(va_display, va_ctx->surface_id[0], &test_image) == VA_STATUS_SUCCESS) {
        va_ctx->is_supports_derive = true;
        _vaDestroyImage(va_display, test_image.image_id);
    }

    int i;
    for (i = 0; i < fmt_count; ++i) {
        if (p_fmt[i].fourcc == VA_FOURCC_YV12) { // we support only VA_FOURCC_YV12 for now...
            if (_vaCreateImage(va_display, &p_fmt[i], width, height, &va_ctx->image )) {
                goto error;
            }
        }
    }

    if (va_ctx->is_supports_derive) {
        _vaDestroyImage(va_display, va_ctx->image.image_id);
        va_ctx->image.image_id = VA_INVALID_ID;
    }

    // prepare the libav hardware context
    struct vaapi_context *hw_context = g_malloc0(sizeof(struct vaapi_context));
    ctx->hwaccel_context = hw_context;

    hw_context->display    = va_display;
    hw_context->config_id  = config_id;
    hw_context->context_id = va_ctx->context_id;

    return 0;

error:
    // TODO: destroy sufaces
    return -1;
}

static bool setup(AVCodecContext *ctx, int width, int height) {
    VAProfile profile;

    int codec_id = ctx->codec_id;
    switch(codec_id)
    {
    case AV_CODEC_ID_MPEG1VIDEO:
    case AV_CODEC_ID_MPEG2VIDEO:
        profile = VAProfileMPEG2Main;
        break;
    case AV_CODEC_ID_MPEG4:
        profile = VAProfileMPEG4AdvancedSimple;
        break;
    case AV_CODEC_ID_WMV3:
        profile = VAProfileVC1Main;
        break;
    case AV_CODEC_ID_VC1:
        profile = VAProfileVC1Advanced;
        break;
    case AV_CODEC_ID_H264:
        profile = VAProfileH264High;
        break;;
    default:
        goto error;
    }

    int num_profiles = _vaMaxNumProfiles(va_display);
    VAProfile *profiles_list = g_malloc0_n(num_profiles, sizeof(VAProfile));
    bool is_supported_profile;
    int i;

    if (!profiles_list) {
        goto error;
    }

    VAStatus status = _vaQueryConfigProfiles(va_display, profiles_list, &num_profiles);
    if (status == VA_STATUS_SUCCESS) {
        for (i = 0; i < num_profiles; ++i) {
            if (profiles_list[i] == profile) {
                is_supported_profile = true;
                break;
            }
        }
    }
    g_free(profiles_list);
    if (!is_supported_profile)
    {
        printf("Codec and profile not supported by the VAAPI device");
        goto error;
    }

    if(create_surfaces(ctx, width, height, profile)) {
        printf("Failed to initialize the VAAPI device\n");
    }

    return true;

error:
    // TODO: error handling
    return false;
}

static void copy_plane(uint8_t *dst,
                      const uint8_t *src, size_t src_pitch,
                      unsigned width, unsigned height)
{
    unsigned int y;
#ifndef TESTING1
    for (y = 0; y < height; y++) {
        memcpy(dst, src, width);
        src += src_pitch;
        dst += src_pitch;
    }
#else
    memcpy(dst, src, width * height);
#endif
}

static void copy_yv12(uint8_t *dst[3],
                             uint8_t *src[3], size_t src_pitch[3],
                             unsigned width, unsigned height)
{
     copy_plane(dst[0],
               src[0], src_pitch[0], width, height);
     copy_plane(dst[1],
               src[2], src_pitch[2], width / 2, height / 2);
     copy_plane(dst[2],
               src[1], src_pitch[1], width / 2, height / 2);
}

static void extract(void* dst, void *src)
{
    AVFrame *frame = (AVFrame *)src;
    VASurfaceID surface_id = (VASurfaceID)(uintptr_t)frame->data[3];

    if (major_version > 0 || minor_version >= 31) {
        if (((_vaSyncSurface2)_vaSyncSurface)(va_display, surface_id)) {
            return;
        }
    } else {
        if (((_vaSyncSurface3)_vaSyncSurface)(va_display, va_ctx->context_id, surface_id)) {
            return;
        }
    }

    if (va_ctx->is_supports_derive) {
        if (_vaDeriveImage(va_display, surface_id, &va_ctx->image) != VA_STATUS_SUCCESS) {
            return;
        }
    } else {
        if (_vaGetImage(va_display, surface_id,
                      0, 0, frame->width, frame->height,
                      va_ctx->image.image_id)) {
            return;
        }
    }

    void *p_base;
    if (_vaMapBuffer(va_display, va_ctx->image.buf, &p_base)) {
        return;
    }

    const uint32_t fourcc = va_ctx->image.format.fourcc;
    if (fourcc == VA_FOURCC_YV12) {
        uint8_t *plane[3];
        size_t  pitch[3];
        int i;

#ifndef TESTING2
        for (i = 0; i < 3; ++i) {
            plane[i] = (uint8_t*)p_base + va_ctx->image.offsets[i];
            pitch[i] = va_ctx->image.pitches[i];
        }
        uint8_t *data[4];
        av_image_fill_pointers(data, PIX_FMT_YUV420P, frame->height, dst, (const int *)pitch);
        copy_yv12(data, plane, pitch, frame->width, frame->height);
#else
        // for performance testing... U, V plane order is reversed
        size_t pict_size = avpicture_get_size(PIX_FMT_YUV420P, frame->width, frame->height);
        memcpy(dst, p_base + va_ctx->image.offsets[0], pict_size);
#endif
    } else {
        return;
    }

    if (_vaUnmapBuffer(va_display, va_ctx->image.buf)) {
        return;
    }

    if (va_ctx->is_supports_derive)
    {
        _vaDestroyImage(va_display, va_ctx->image.image_id);
        va_ctx->image.image_id = VA_INVALID_ID;
    }

    return;
}

static int get_surface(AVCodecContext *p_context,
                               AVFrame *frame)
{
    int i;
    for (i = 0; i < SURFACE_COUNT; ++i) {
        if (va_ctx->surface_is_occupied[i]) continue;

        break;
    }

    frame->data[0] = (void *)(uintptr_t)va_ctx->surface_id[i];
    frame->data[3] = frame->data[0];
    frame->type = FF_BUFFER_TYPE_USER;
    frame->opaque = (void *)&(va_ctx->surface_is_occupied[i]);
    // is_occupied = true;
    *((bool *)frame->opaque) = true;

    return 0;
}

static void release_surface(AVCodecContext *p_context,
                                    AVFrame *frame)
{
    int i;
    for (i = 0; i < 4; ++i) {
        frame->data[i] = NULL;
    }

    // is_occupied = false;
    *((bool *)frame->opaque) = false;
}

CodecPlugin vaapi_plugin = {
    .name = "VA-API",
    .pix_fmt = PIX_FMT_VAAPI_VLD,
    .output_pix_fmt = PIX_FMT_YUV420P,
    .probe = probe,
    .setup = setup,
    .get_buffer = get_surface,
    .release_buffer = release_surface,
    .get_picture = extract,
};
