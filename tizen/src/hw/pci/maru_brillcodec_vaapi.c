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

#define DEFAULT_SURFACE_COUNT   4

#include "debug_ch.h"

/* define debug channel */
MULTI_DEBUG_CHANNEL(qemu, vaapi);

struct SurfaceState;
typedef struct SurfaceState SurfaceState;

typedef struct {
    void *display;
    VAConfigID config_id;
    VAContextID context_id;

    unsigned int surface_count;
    VASurfaceID *surface_id;
    SurfaceState *surface_state;

    VAImage image;
    bool is_supports_derive;
} VAPluginContext;

struct SurfaceState {
    VAPluginContext *va_ctx;
    bool is_occupied;
};

static void *va_display;
static int va_major_version, va_minor_version;

// FIXME
//static VAPluginContext *va_ctx = &(VAPluginContext) {};

// fuction pointers to VAAPI
VADisplay (*_vaGetDisplay)(Display *);
VAStatus (*_vaInitialize)(VADisplay, int *, int *);

int (*_vaMaxNumProfiles)(VADisplay);
VAStatus (*_vaQueryConfigProfiles)(VADisplay, VAProfile *, int *);
VAStatus (*_vaGetConfigAttributes)(VADisplay, VAProfile, VAEntrypoint, VAConfigAttrib *, int);
VAStatus (*_vaCreateConfig)(VADisplay, VAProfile, VAEntrypoint, VAConfigAttrib *, int, VAConfigID *);
VAStatus (*_vaDestroyConfig)(VADisplay, VAConfigID);

void (*_vaCreateSurfaces)(void);
// for VAAPI version >= 0.34
#if VA_CHECK_VERSION(0, 34, 0)
typedef VAStatus (*_vaCreateSurfaces8)(VADisplay, unsigned int, unsigned int, unsigned int, VASurfaceID *,
            unsigned int, VASurfaceAttrib *, unsigned int);
#endif
// for VAAPI version < 0.34
typedef VAStatus (*_vaCreateSurfaces6)(VADisplay, int, int, int, int, VASurfaceID *);
VAStatus (*_vaDestroySurfaces)(VADisplay, VASurfaceID *, int);

VAStatus (*_vaCreateContext)(VADisplay, VAConfigID, int, int, int, VASurfaceID *, int, VAContextID *);
VAStatus (*_vaDestroyContext)(VADisplay, VAContextID);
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

static inline bool check_version(int major, int minor)
{
    if (va_major_version > major ||
        (va_major_version == major && va_minor_version >= minor)) {
        return true;
    }

    return false;
}

static bool initialize(void)
{
    if (!va_display) {
        Display *display = XOpenDisplay(NULL);
        if (!display)
        {
            ERR("Could not connect to x server\n");
            return false;
        }

        va_display = _vaGetDisplay(display);
        if (!va_display)
        {
            ERR("Could not get a VAAPI device\n");
            return false;
        }

        if (_vaInitialize(va_display, &va_major_version, &va_minor_version))
        {
            va_display = NULL;
            ERR("Failed to initialize the VAAPI device\n");
            return false;
        }
    }

    return true;
}

#define DLSYM(func) \
    { _##func = dlsym(handle, #func); \
                    if (!_##func) { goto error; } }

static bool probe(void)
{
    // "libva-x11.so.1" on some Ubuntu version missed dependency
    // to "libva.so.1". To avoid "undefined symbol" error,
    // we should use "RTLD_GLOBAL" flag.
    void *handle = dlopen("libva.so.1", RTLD_NOW | RTLD_GLOBAL);
    if (!handle) {
        goto error;
    }

    DLSYM(vaInitialize);
    DLSYM(vaMaxNumProfiles);
    DLSYM(vaQueryConfigProfiles);
    DLSYM(vaGetConfigAttributes);
    DLSYM(vaCreateConfig);
    DLSYM(vaDestroyConfig);
    DLSYM(vaCreateSurfaces);
    DLSYM(vaDestroySurfaces);
    DLSYM(vaCreateContext);
    DLSYM(vaDestroyContext);
    DLSYM(vaMaxNumImageFormats);
    DLSYM(vaQueryImageFormats);
    DLSYM(vaDeriveImage);
    DLSYM(vaCreateImage);
    DLSYM(vaDestroyImage);
    DLSYM(vaSyncSurface);
    DLSYM(vaGetImage);
    DLSYM(vaMapBuffer);
    DLSYM(vaUnmapBuffer);

    handle = dlopen("libva-x11.so.1", RTLD_NOW);
    if (!handle) {
        goto error;
    }

    DLSYM(vaGetDisplay);

    // we initialize vaapi now for sure...
    if (!initialize()) {
        ERR("Can not initialize VA-API\n");
        return false;
    }

    return true;

error:
    ERR("plugin load failed : %s\n", dlerror());

    return false;
}

static int create_surfaces(VAPluginContext *va_ctx, int width, int height,
                            VAProfile profile, int surface_count)
{
    assert(width > 0 && height > 0);

    int i;
    VAImageFormat *p_fmt = NULL;

    /* Create a VA configuration */
    VAConfigAttrib attrib;
    memset(&attrib, 0, sizeof(attrib));
    attrib.type = VAConfigAttribRTFormat;
    if (_vaGetConfigAttributes(va_ctx->display,
                               profile, VAEntrypointVLD, &attrib, 1)) {
        goto error;
    }

    /* Not sure what to do if not, I don't have a way to test */
    if ((attrib.value & VA_RT_FORMAT_YUV420) == 0)
        goto error;

    if (_vaCreateConfig(va_ctx->display,
                        profile, VAEntrypointVLD, &attrib, 1, &va_ctx->config_id)) {
        goto error;
    }

    // va_ctx->surface_count = DEFAULT_SURFACE_COUNT; // FIXME
    va_ctx->surface_count = surface_count;

    va_ctx->surface_id = g_malloc_n(va_ctx->surface_count, sizeof(VASurfaceID));
    va_ctx->surface_state = g_malloc_n(va_ctx->surface_count, sizeof(SurfaceState));

    for (i = 0; i < va_ctx->surface_count; ++i) {
        va_ctx->surface_state[i].va_ctx = va_ctx;
        va_ctx->surface_state[i].is_occupied = false;
    }

    /* Create surfaces */
    if (check_version(0, 34)) {
#if VA_CHECK_VERSION(0, 34, 0)
        if (((_vaCreateSurfaces8)_vaCreateSurfaces)(va_ctx->display, VA_RT_FORMAT_YUV420, width, height,
                    va_ctx->surface_id, va_ctx->surface_count, NULL, 0)) {
            goto error;
        }
#else
        ERR("Can not run with VA-API version (%d, %d)\n", va_major_version, va_minor_version);
        goto error;
#endif
    } else {
        if (((_vaCreateSurfaces6)_vaCreateSurfaces)(va_ctx->display, width, height, VA_RT_FORMAT_YUV420,
                    va_ctx->surface_count, va_ctx->surface_id)) {
            ERR("Can not run with VA-API version (%d, %d)\n", va_major_version, va_minor_version);
            goto error;
        }
    }

    va_ctx->context_id = VA_INVALID_ID;
    /* Create a context */
    if (_vaCreateContext(va_ctx->display, va_ctx->config_id,
                         width, height, VA_PROGRESSIVE,
                         va_ctx->surface_id, va_ctx->surface_count, &va_ctx->context_id)) {
        goto error;
    }

    int fmt_count = _vaMaxNumImageFormats(va_ctx->display);
    p_fmt = g_malloc0_n(fmt_count, sizeof(*p_fmt));
    if (!p_fmt) {
        goto error;
    }

    if (_vaQueryImageFormats(va_ctx->display, p_fmt, &fmt_count)) {
        goto error;
    }

    VAImage test_image;
    if (_vaDeriveImage(va_ctx->display, va_ctx->surface_id[0], &test_image) == VA_STATUS_SUCCESS) {
        va_ctx->is_supports_derive = true;
        _vaDestroyImage(va_ctx->display, test_image.image_id);
    }

    for (i = 0; i < fmt_count; ++i) {
        if (p_fmt[i].fourcc == VA_FOURCC_YV12) { // we support only VA_FOURCC_YV12 for now...
            if (_vaCreateImage(va_ctx->display, &p_fmt[i], width, height, &va_ctx->image)) {
                goto error;
            }
        }
    }

    if (va_ctx->is_supports_derive) {
        _vaDestroyImage(va_ctx->display, va_ctx->image.image_id);
        va_ctx->image.image_id = VA_INVALID_ID;
    }

    g_free(p_fmt);
    return 0;

error:
    g_free(p_fmt);
    return -1;
}

static void cleanup(void *opaque)
{
    VAPluginContext *va_ctx = (VAPluginContext *)opaque;

    if (va_ctx->context_id) {
        _vaDestroyContext(va_ctx->display, va_ctx->context_id);
        va_ctx->context_id = 0;
    }

    if (va_ctx->surface_id) {
        _vaDestroySurfaces(va_ctx->display, va_ctx->surface_id, va_ctx->surface_count);
        va_ctx->surface_id = NULL;
    }

    if (va_ctx->config_id) {
        _vaDestroyConfig(va_ctx->display, va_ctx->config_id);
        va_ctx->config_id = 0;
    }

    g_free(va_ctx->surface_id);
    g_free(va_ctx->surface_state);
    g_free(va_ctx);
}


static void *setup(AVCodecContext *ctx, int width, int height) {
    VAPluginContext *va_ctx = g_malloc0(sizeof(VAPluginContext));
    va_ctx->display = va_display;

    VAProfile profile;
    int surface_count = 0;
    int codec_id = ctx->codec_id;

    switch(codec_id)
    {
    case AV_CODEC_ID_MPEG1VIDEO:
    case AV_CODEC_ID_MPEG2VIDEO:
        profile = VAProfileMPEG2Main;
        surface_count = 2 + 2;
        break;
    case AV_CODEC_ID_MPEG4:
        profile = VAProfileMPEG4AdvancedSimple;
        surface_count = 2 + 1;
        break;
    case AV_CODEC_ID_WMV3:
        profile = VAProfileVC1Main;
        surface_count = 2 + 1;
        break;
    case AV_CODEC_ID_VC1:
        profile = VAProfileVC1Advanced;
        surface_count = 2 + 1;
        break;
    case AV_CODEC_ID_H264:
        profile = VAProfileH264High;
        surface_count = 16 + ctx->thread_count + 2;
        break;;
    default:
        goto error;
    }

    int num_profiles = _vaMaxNumProfiles(va_ctx->display);
    VAProfile *profiles_list = g_malloc0_n(num_profiles, sizeof(VAProfile));
    bool is_supported_profile;
    int i;

    if (!profiles_list) {
        goto error;
    }

    VAStatus status = _vaQueryConfigProfiles(va_ctx->display, profiles_list, &num_profiles);
    if (status == VA_STATUS_SUCCESS) {
        for (i = 0; i < num_profiles; ++i) {
            if (profiles_list[i] == profile) {
                is_supported_profile = true;
                break;
            }
        }
    }
    g_free(profiles_list);

    if (!is_supported_profile) {
        ERR("Codec and profile not supported by the VAAPI device");
        goto error;
    }


    if (create_surfaces(va_ctx, width, height, profile, surface_count)) {
        ERR("Failed to initialize the VAAPI device\n");
        goto error;
    }

    // prepare the libav hardware context
    struct vaapi_context *hw_context = g_malloc0(sizeof(struct vaapi_context));
    ctx->hwaccel_context = hw_context;

    hw_context->display    = va_ctx->display;
    hw_context->config_id  = va_ctx->config_id;
    hw_context->context_id = va_ctx->context_id;

    return va_ctx;

error:
    cleanup(va_ctx);
    g_free(va_ctx);
    return NULL;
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
    VAPluginContext *va_ctx = (VAPluginContext *)((SurfaceState *)frame->opaque)->va_ctx;

    if (check_version(0, 31)) {
        if (((_vaSyncSurface2)_vaSyncSurface)(va_ctx->display, surface_id)) {
            return;
        }
    } else {
        if (((_vaSyncSurface3)_vaSyncSurface)(va_ctx->display, va_ctx->context_id, surface_id)) {
            return;
        }
    }

    if (va_ctx->is_supports_derive) {
        if (_vaDeriveImage(va_ctx->display, surface_id, &va_ctx->image) != VA_STATUS_SUCCESS) {
            return;
        }
    } else {
        if (_vaGetImage(va_ctx->display, surface_id,
                      0, 0, frame->width, frame->height,
                      va_ctx->image.image_id)) {
            return;
        }
    }

    void *p_base;
    if (_vaMapBuffer(va_ctx->display, va_ctx->image.buf, &p_base)) {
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

    if (_vaUnmapBuffer(va_ctx->display, va_ctx->image.buf)) {
        return;
    }

    if (va_ctx->is_supports_derive)
    {
        _vaDestroyImage(va_ctx->display, va_ctx->image.image_id);
        va_ctx->image.image_id = VA_INVALID_ID;
    }

    return;
}

#if LIBAVCODEC_VERSION_CHECK
static void release_surface(AVCodecContext *ctx, AVFrame *frame)
{
    int i;

    for (i = 0; i < 4; ++i) {
        frame->data[i] = NULL;
    }

    ((SurfaceState *)frame->opaque)->is_occupied = false;
}
#else
static void release_surface(void *opaque, uint8_t *data)
{
    ((SurfaceState *)opaque)->is_occupied = false;
}
#endif

static int get_surface(AVCodecContext *ctx,
                               AVFrame *frame)
{
    int i;
    VAPluginContext *va_ctx = (VAPluginContext *)get_plugin_context(ctx);

    for (i = 0; i < va_ctx->surface_count; ++i) {
        if (va_ctx->surface_state[i].is_occupied) {
            continue;
        }

        break;
    }

    va_ctx->surface_state[i].is_occupied = true;

    frame->data[0] = (void *)(uintptr_t)va_ctx->surface_id[i];
    frame->data[3] = frame->data[0];

    frame->opaque = (void *)&(va_ctx->surface_state[i]);

#if LIBAVCODEC_VERSION_CHECK
    frame->type = FF_BUFFER_TYPE_USER;
#else
    frame->buf[0] = av_buffer_create(frame->data[0], 0, release_surface, frame->opaque, 0);
    if (!frame->buf[0]) {
        ERR("failed to create AVBufferRef\n");
    }
#endif

    return 0;
}

CodecPlugin vaapi_plugin = {
    .name = "VA-API",
    .pix_fmt = PIX_FMT_VAAPI_VLD,
    .output_pix_fmt = PIX_FMT_YUV420P,
    .probe = probe,
    .setup = setup,
    .cleanup = cleanup,
    .get_buffer = get_surface,
#if LIBAVCODEC_VERSION_CHECK
    .release_buffer = release_surface;
#endif
    .get_picture = extract,
};
