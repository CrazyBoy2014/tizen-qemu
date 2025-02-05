/*
 * yagl
 *
 * Copyright (c) 2000 - 2013 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Stanislav Vorobiov <s.vorobiov@samsung.com>
 * Jinhyung Jo <jinhyung.jo@samsung.com>
 * YeongKyoon Lee <yeongkyoon.lee@samsung.com>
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
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

#include "yagl_inc/GL/gl.h"
#include <OpenGL/OpenGL.h>
#include "yagl_egl_driver.h"
#include "yagl_dyn_lib.h"
#include "yagl_log.h"
#include "yagl_egl_native_config.h"
#include "yagl_egl_surface_attribs.h"
#include "yagl_process.h"
#include "yagl_thread.h"

#define LIBGL_IMAGE_NAME \
"/System/Library/Frameworks/OpenGL.framework/Libraries/libGL.dylib"

#ifndef kCGLPFAOpenGLProfile
#   define kCGLPFAOpenGLProfile 99
#   define kCGLOGLPVersion_3_2_Core 0x3200
#   define kCGLOGLPVersion_Legacy 0x1000
#endif

#define YAGL_EGL_CGL_GET_CONFIG_ATTRIB_RET(index, attribute, value) \
    error = CGLDescribePixelFormat(pixel_format, (index), (attribute), (value)); \
    if (error) { \
        YAGL_LOG_WARN("CGLDescribePixelFormat failed to get " #attribute); \
        YAGL_LOG_FUNC_EXIT(NULL); \
        return false; \
    }

static const CGLPixelFormatAttribute prefered_pixel_format_legacy_attrs[] =
{
    kCGLPFAAccelerated,
    kCGLPFAMinimumPolicy,
    kCGLPFAColorSize, 32,
    kCGLPFAAlphaSize, 8,
    kCGLPFADepthSize, 24,
    kCGLPFAStencilSize, 8,
    kCGLPFAMultisample,
    kCGLPFASampleBuffers, 1,
    kCGLPFASamples, 4,
    kCGLPFAOpenGLProfile, kCGLOGLPVersion_Legacy,
    0
};

static const CGLPixelFormatAttribute prefered_pixel_format_3_2_core_attrs[] =
{
    kCGLPFAAccelerated,
    kCGLPFAMinimumPolicy,
    kCGLPFAColorSize, 32,
    kCGLPFAAlphaSize, 8,
    kCGLPFADepthSize, 24,
    kCGLPFAStencilSize, 8,
    kCGLPFAMultisample,
    kCGLPFASampleBuffers, 1,
    kCGLPFASamples, 4,
    kCGLPFAOpenGLProfile, kCGLOGLPVersion_3_2_Core,
    0
};

static const CGLPixelFormatAttribute pixel_format_legacy_attrs[] =
{
    kCGLPFAAccelerated,
    kCGLPFAMinimumPolicy,
    kCGLPFAColorSize, 32,
    kCGLPFAAlphaSize, 8,
    kCGLPFADepthSize, 24,
    kCGLPFAStencilSize, 8,
    kCGLPFAOpenGLProfile, kCGLOGLPVersion_Legacy,
    0
};

static const CGLPixelFormatAttribute pixel_format_3_2_core_attrs[] =
{
    kCGLPFAAccelerated,
    kCGLPFAMinimumPolicy,
    kCGLPFAColorSize, 32,
    kCGLPFAAlphaSize, 8,
    kCGLPFADepthSize, 24,
    kCGLPFAStencilSize, 8,
    kCGLPFAOpenGLProfile, kCGLOGLPVersion_3_2_Core,
    0
};

struct yagl_egl_cgl
{
    struct yagl_egl_driver base;

    CGLPixelFormatObj pixel_format_legacy;
    CGLPixelFormatObj pixel_format_legacy_ms;
    CGLPixelFormatObj pixel_format_3_2_core;
    CGLPixelFormatObj pixel_format_3_2_core_ms;
};

struct yagl_egl_cgl_context
{
    CGLContextObj base;

    bool is_3_2_core;
};

static const char *gl_3_2_check_funcs[] =
{
    "glGenTransformFeedbacks",
    "glBindTransformFeedback",
    "glPauseTransformFeedback",
    "glResumeTransformFeedback",
    "glDeleteTransformFeedbacks",
    "glVertexAttribDivisor"
};

static bool yagl_egl_cgl_get_gl_version(struct yagl_egl_cgl *egl_cgl,
                                        const char *gl_version,
                                        yagl_gl_version *version)
{
    CGLError error;
    bool res = false;
    CGLPixelFormatObj pixel_format;
    int n;
    unsigned int i;
    YAGL_LOG_NO_TS;

    YAGL_LOG_FUNC_ENTER(yagl_egl_cgl_get_gl_version, NULL);

    if (gl_version) {
        if (strcmp(gl_version, "2") == 0) {
            YAGL_LOG_INFO("GL_VERSION forces OpenGL version to 2.1");
            *version = yagl_gl_2;
            res = true;
        } else if (strcmp(gl_version, "3_2") == 0) {
            YAGL_LOG_INFO("GL_VERSION forces OpenGL version to 3.2");
            *version = yagl_gl_3_2;
            res = true;
        } else {
            YAGL_LOG_CRITICAL("Bad GL_VERSION value = %s", gl_version);
        }

        goto out;
    }

    error = CGLChoosePixelFormat(pixel_format_3_2_core_attrs,
                                 &pixel_format,
                                 &n);

    if (error) {
        YAGL_LOG_INFO("CGLChoosePixelFormat failed for 3_2_core attrs: %s, using OpenGL 2.1", CGLErrorString(error));
        *version = yagl_gl_2;
        res = true;
        goto out;
    }

    if (!pixel_format) {
        YAGL_LOG_INFO("CGLChoosePixelFormat failed to find formats for 3_2_core attrs, using OpenGL 2.1");
        *version = yagl_gl_2;
        res = true;
        goto out;
    }

    CGLDestroyPixelFormat(pixel_format);

    for (i = 0;
         i < sizeof(gl_3_2_check_funcs)/sizeof(gl_3_2_check_funcs[0]);
         ++i) {
        if (!yagl_dyn_lib_get_sym(egl_cgl->base.dyn_lib,
                                  gl_3_2_check_funcs[i])) {
            YAGL_LOG_INFO("Failed to find function \"%s\", using OpenGL 2.1",
                          gl_3_2_check_funcs[i]);
            *version = yagl_gl_2;
            res = true;
            goto out;
        }
    }

    YAGL_LOG_INFO("Using OpenGL 3.2");
    *version = yagl_gl_3_2;
    res = true;

out:
    if (res) {
        YAGL_LOG_FUNC_EXIT("%d, version = %u", res, *version);
    } else {
        YAGL_LOG_FUNC_EXIT("%d", res);
    }

    return res;
}

static EGLNativeDisplayType yagl_egl_cgl_display_open(struct yagl_egl_driver *driver)
{
    YAGL_LOG_NO_TS;

    YAGL_LOG_FUNC_ENTER(yagl_egl_cgl_display_open, NULL);

    YAGL_LOG_FUNC_EXIT("%p", (void*)1);

    return (EGLNativeDisplayType)1;
}

static void yagl_egl_cgl_display_close(struct yagl_egl_driver *driver,
                                       EGLNativeDisplayType dpy)
{
    YAGL_LOG_NO_TS;

    YAGL_LOG_FUNC_ENTER(yagl_egl_cgl_display_close, "%p", dpy);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static bool yagl_egl_cgl_config_fill(CGLPixelFormatObj pixel_format,
                                     struct yagl_egl_native_config *cfg,
                                     int screen_idx, int cfg_idx)
{
    int buffer_size = 0;
    int alpha_size = 0;
    int depth_size = 0;
    int stencil_size = 0;
    int samples_per_pixel = 0;
    CGLError error;
    YAGL_LOG_NO_TS;

    YAGL_LOG_FUNC_ENTER(yagl_egl_cgl_config_fill, NULL);

    YAGL_EGL_CGL_GET_CONFIG_ATTRIB_RET(screen_idx, kCGLPFAAlphaSize, &alpha_size);
    YAGL_EGL_CGL_GET_CONFIG_ATTRIB_RET(screen_idx, kCGLPFADepthSize, &depth_size);
    YAGL_EGL_CGL_GET_CONFIG_ATTRIB_RET(screen_idx, kCGLPFAStencilSize, &stencil_size);
    YAGL_EGL_CGL_GET_CONFIG_ATTRIB_RET(screen_idx, kCGLPFAColorSize, &buffer_size);

    YAGL_EGL_CGL_GET_CONFIG_ATTRIB_RET(screen_idx, kCGLPFASamples, &samples_per_pixel);

    yagl_egl_native_config_init(cfg);

    cfg->config_id = cfg_idx;
    cfg->red_size = 8;
    cfg->green_size = 8;
    cfg->blue_size = 8;
    cfg->alpha_size = alpha_size;
    cfg->buffer_size = buffer_size;
    cfg->stencil_size = stencil_size;
    cfg->depth_size = depth_size;
    cfg->samples_per_pixel = samples_per_pixel;
    cfg->caveat = EGL_NONE;
    cfg->frame_buffer_level = 0;
    cfg->max_pbuffer_width = 4096;
    cfg->max_pbuffer_height = 4096;
    cfg->max_pbuffer_size = 4096 * 4096;
    cfg->max_swap_interval = 1000;
    cfg->min_swap_interval = 0;
    cfg->native_visual_id = 0;
    cfg->native_visual_type = EGL_NONE;
    cfg->transparent_type = EGL_NONE;
    cfg->trans_red_val = 0;
    cfg->trans_green_val = 0;
    cfg->trans_blue_val = 0;
    cfg->driver_data = pixel_format;

    YAGL_LOG_FUNC_EXIT(NULL);

    return true;
}

static struct yagl_egl_native_config
    *yagl_egl_cgl_config_enum(struct yagl_egl_driver *driver,
                              EGLNativeDisplayType dpy,
                              int *num_configs)
{
    struct yagl_egl_cgl *egl_cgl = (struct yagl_egl_cgl*)driver;
    struct yagl_egl_native_config *cfgs = NULL;
    CGLPixelFormatObj pixel_format = NULL, pixel_format_ms = NULL;
    int n = 0, n_ms = 0;
    int screen_idx, cfg_idx;
    CGLError error;
    YAGL_LOG_NO_TS;

    YAGL_LOG_FUNC_ENTER(yagl_egl_cgl_config_enum, "%p", dpy);

    *num_configs = 0;

    if (egl_cgl->base.gl_version >= yagl_gl_3_2) {
        pixel_format = egl_cgl->pixel_format_3_2_core;
        pixel_format_ms = egl_cgl->pixel_format_3_2_core_ms;
    } else {
        pixel_format = egl_cgl->pixel_format_legacy;
        pixel_format_ms = egl_cgl->pixel_format_legacy_ms;
    }

    error = CGLDescribePixelFormat(pixel_format,
                                   0,
                                   kCGLPFAVirtualScreenCount,
                                   &n);
    if (error) {
        YAGL_LOG_ERROR("CGLDescribePixelFormat failed: %s",
                       CGLErrorString(error));
        return NULL;
    }

    if (pixel_format_ms) {
        error = CGLDescribePixelFormat(pixel_format_ms,
                                       0,
                                       kCGLPFAVirtualScreenCount,
                                       &n_ms);
        if (error) {
            YAGL_LOG_ERROR("CGLDescribePixelFormat failed: %s",
                           CGLErrorString(error));
            return NULL;
        }
    }

    YAGL_LOG_TRACE("got %d config", n + n_ms);

    cfgs = g_new0(struct yagl_egl_native_config, n + n_ms);

    for (screen_idx = 0, cfg_idx = 0; screen_idx < n; ++screen_idx) {
        if (yagl_egl_cgl_config_fill(pixel_format,
                                     &cfgs[cfg_idx],
                                     screen_idx, cfg_idx)) {
            ++cfg_idx;
        }
    }
    if (pixel_format_ms) {
        for (screen_idx = 0; screen_idx < n_ms; ++screen_idx) {
            if (yagl_egl_cgl_config_fill(pixel_format_ms,
                                         &cfgs[cfg_idx],
                                         screen_idx, cfg_idx)) {
                ++cfg_idx;
            }
        }
    }

    if (cfg_idx < n + n_ms) {
        cfgs = g_renew(struct yagl_egl_native_config,
                       cfgs,
                       cfg_idx);
    }

    *num_configs = cfg_idx;

    YAGL_LOG_FUNC_EXIT(NULL);

    return cfgs;
}

static void yagl_egl_cgl_config_cleanup(struct yagl_egl_driver *driver,
                                        EGLNativeDisplayType dpy,
                                        const struct yagl_egl_native_config *cfg)
{
    YAGL_LOG_NO_TS;

    YAGL_LOG_FUNC_ENTER(yagl_egl_cgl_config_cleanup,
                        "dpy = %p, cfg = %d",
                        dpy,
                        cfg->config_id);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static EGLSurface yagl_egl_cgl_pbuffer_surface_create(struct yagl_egl_driver *driver,
                                                      EGLNativeDisplayType dpy,
                                                      const struct yagl_egl_native_config *cfg,
                                                      EGLint width,
                                                      EGLint height,
                                                      const struct yagl_egl_pbuffer_attribs *attribs)
{
    CGLPBufferObj pbuffer = NULL;
    CGLError error;
    YAGL_LOG_NO_TS;

    YAGL_LOG_FUNC_ENTER(yagl_egl_cgl_pbuffer_surface_create,
                        "dpy = %p, width = %d, height = %d",
                        dpy,
                        width,
                        height);

    // TODO: Migrate to Metal Framework
    // CGLCreatePBuffer is deprecated on MAC.
    // Below hack is to fix Emulator launch issue on MAC.
    // The surface returned by CGLCreatePBuffer is not used in case of opengl 3.2
    // Hence return dummy surface in case of opengl 3.2 instead of returning null and exiting.
    if (driver->gl_version > yagl_gl_2) {
       YAGL_LOG_INFO("Creating Dummy EGLSurface\n");
       pbuffer = (EGLSurface)1;
    }
    else {
        error = CGLCreatePBuffer(width, height, GL_TEXTURE_2D, GL_RGBA,
                                0, &pbuffer);

        if (error) {
            YAGL_LOG_ERROR("CGLCreatePBuffer failed: %s", CGLErrorString(error));
            pbuffer = NULL;
        }
    }
    YAGL_LOG_FUNC_EXIT("%p", pbuffer);

    return pbuffer;
}

static void yagl_egl_cgl_pbuffer_surface_destroy(struct yagl_egl_driver *driver,
                                                 EGLNativeDisplayType dpy,
                                                 EGLSurface sfc)
{
    CGLError error;
    YAGL_LOG_NO_TS;

    YAGL_LOG_FUNC_ENTER(yagl_egl_cgl_pbuffer_surface_destroy,
                        "dpy = %p, sfc = %p",
                        dpy,
                        sfc);
    if (!(driver->gl_version > yagl_gl_2)) {
        error = CGLDestroyPBuffer((CGLPBufferObj)sfc);

        if (error) {
            YAGL_LOG_ERROR("CGLDestroyPBuffer failed: %s", CGLErrorString(error));
        }
    }

    YAGL_LOG_FUNC_EXIT(NULL);
}

static EGLContext yagl_egl_cgl_context_create(struct yagl_egl_driver *driver,
                                              EGLNativeDisplayType dpy,
                                              const struct yagl_egl_native_config *cfg,
                                              EGLContext share_context,
                                              int version)
{
    struct yagl_egl_cgl *egl_cgl = (struct yagl_egl_cgl*)driver;
    struct yagl_egl_cgl_context *ctx = NULL;
    CGLContextObj share_ctx;
    CGLError error;
    YAGL_LOG_NO_TS;

    YAGL_LOG_FUNC_ENTER(yagl_egl_cgl_context_create,
                        "dpy = %p, share_context = %p, version = %d",
                        dpy,
                        share_context,
                        version);

    ctx = g_malloc0(sizeof(*ctx));

    if (share_context != EGL_NO_CONTEXT) {
        share_ctx = ((struct yagl_egl_cgl_context*)share_context)->base;
    } else {
        share_ctx = NULL;
    }

    if (egl_cgl->base.gl_version > yagl_gl_2) {
        ctx->is_3_2_core = true;
    } else {
        ctx->is_3_2_core = false;
    }
    error = CGLCreateContext((CGLPixelFormatObj)cfg->driver_data,
                             share_ctx,
                             &ctx->base);

    if (error) {
        YAGL_LOG_ERROR("CGLCreateContext failed: %s", CGLErrorString(error));
        g_free(ctx);
        ctx = NULL;
    }

    YAGL_LOG_FUNC_EXIT("%p", ctx);

    return (EGLContext)ctx;
}

static void yagl_egl_cgl_context_destroy(struct yagl_egl_driver *driver,
                                         EGLNativeDisplayType dpy,
                                         EGLContext ctx)
{
    CGLError error;
    YAGL_LOG_NO_TS;

    YAGL_LOG_FUNC_ENTER(yagl_egl_cgl_context_destroy,
                        "dpy = %p, ctx = %p",
                        dpy,
                        ctx);

    error = CGLDestroyContext(((struct yagl_egl_cgl_context*)ctx)->base);

    if (error) {
        YAGL_LOG_ERROR("CGLDestroyContext failed: %s", CGLErrorString(error));
    }

    g_free(ctx);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static bool yagl_egl_cgl_make_current(struct yagl_egl_driver *driver,
                                      EGLNativeDisplayType dpy,
                                      EGLSurface draw,
                                      EGLSurface read,
                                      EGLContext ctx)
{
    struct yagl_egl_cgl_context *cgl_ctx = (struct yagl_egl_cgl_context*)ctx;
    CGLPBufferObj draw_pbuffer = (CGLPBufferObj)draw;
    CGLPBufferObj read_pbuffer = (CGLPBufferObj)read;
    CGLError error;
    YAGL_LOG_NO_TS;

    YAGL_LOG_FUNC_ENTER(yagl_egl_cgl_make_current,
                        "dpy = %p, draw = %p, read = %p, ctx = %p",
                        dpy,
                        draw,
                        read,
                        ctx);
    // Call CGLSetPBuffer only in case a valid CGLCreatePBuffer is created.
    if (cgl_ctx && !cgl_ctx->is_3_2_core) {
        if (read_pbuffer) {
            error = CGLSetPBuffer(cgl_ctx->base, read_pbuffer, 0, 0, 0);

            if (error) {
                YAGL_LOG_ERROR("CGLSetPBuffer failed for read: %s", CGLErrorString(error));
                goto fail;
            }
        }

        if (draw_pbuffer) {
            error = CGLSetPBuffer(cgl_ctx->base, draw_pbuffer, 0, 0, 0);

            if (error) {
                YAGL_LOG_ERROR("CGLSetPBuffer failed for draw: %s", CGLErrorString(error));
                goto fail;
            }
        }
    }

    error = CGLSetCurrentContext(cgl_ctx ? cgl_ctx->base : NULL);

    if (error) {
        YAGL_LOG_ERROR("CGLSetCurrentContext failed: %s", CGLErrorString(error));
        goto fail;
    }

    YAGL_LOG_FUNC_EXIT("context %p was made current", cgl_ctx);

    return true;

fail:
    YAGL_LOG_FUNC_EXIT("Failed to make context %p current", cgl_ctx);

    return false;
}

static void yagl_egl_cgl_destroy(struct yagl_egl_driver *driver)
{
    struct yagl_egl_cgl *egl_cgl = (struct yagl_egl_cgl*)driver;
    YAGL_LOG_NO_TS;

    YAGL_LOG_FUNC_ENTER(yagl_egl_cgl_destroy, NULL);

    CGLDestroyPixelFormat(egl_cgl->pixel_format_legacy);
    if (egl_cgl->pixel_format_legacy_ms) {
        CGLDestroyPixelFormat(egl_cgl->pixel_format_legacy_ms);
    }
    if (egl_cgl->pixel_format_3_2_core) {
        CGLDestroyPixelFormat(egl_cgl->pixel_format_3_2_core);
    }
    if (egl_cgl->pixel_format_3_2_core_ms) {
        CGLDestroyPixelFormat(egl_cgl->pixel_format_3_2_core_ms);
    }

    yagl_egl_driver_cleanup(&egl_cgl->base);

    g_free(egl_cgl);

    YAGL_LOG_FUNC_EXIT(NULL);
}

struct yagl_egl_driver *yagl_egl_driver_create(void *display,
                                               const char *gl_version)
{
    CGLError error;
    struct yagl_egl_cgl *egl_cgl;
    int n;
    YAGL_LOG_NO_TS;

    YAGL_LOG_FUNC_ENTER(yagl_egl_driver_create, NULL);

    egl_cgl = g_malloc0(sizeof(*egl_cgl));

    yagl_egl_driver_init(&egl_cgl->base);

    egl_cgl->base.dyn_lib = yagl_dyn_lib_create();

    if (!egl_cgl->base.dyn_lib) {
        goto fail;
    }

    if (!yagl_dyn_lib_load(egl_cgl->base.dyn_lib, LIBGL_IMAGE_NAME)) {
        YAGL_LOG_ERROR("Unable to load " LIBGL_IMAGE_NAME ": %s",
                       yagl_dyn_lib_get_error(egl_cgl->base.dyn_lib));
        goto fail;
    }

    if (!yagl_egl_cgl_get_gl_version(egl_cgl,
                                     gl_version,
                                     &egl_cgl->base.gl_version)) {
        goto fail;
    }

    error = CGLChoosePixelFormat(prefered_pixel_format_legacy_attrs,
                                 &egl_cgl->pixel_format_legacy_ms,
                                 &n);
    if (error || !egl_cgl->pixel_format_legacy_ms || n == 0) {
        YAGL_LOG_WARN("CGLChoosePixelFormat failed for legacy attrs with multisampling");
        egl_cgl->pixel_format_legacy_ms = NULL;
    }

    error = CGLChoosePixelFormat(pixel_format_legacy_attrs,
                                 &egl_cgl->pixel_format_legacy,
                                 &n);
    if (error || !egl_cgl->pixel_format_legacy || n == 0) {
        YAGL_LOG_ERROR("CGLChoosePixelFormat failed to find formats for legacy attrs");
        goto fail;
    }

    if (egl_cgl->base.gl_version >= yagl_gl_3_2) {
        error = CGLChoosePixelFormat(prefered_pixel_format_3_2_core_attrs,
                                     &egl_cgl->pixel_format_3_2_core_ms,
                                     &n);
        if (error || !egl_cgl->pixel_format_3_2_core_ms || n == 0) {
            YAGL_LOG_ERROR("CGLChoosePixelFormat failed for 3_2_core attrs with multisampling");
            egl_cgl->pixel_format_3_2_core_ms = NULL;
        }

        error = CGLChoosePixelFormat(pixel_format_3_2_core_attrs,
                                     &egl_cgl->pixel_format_3_2_core,
                                     &n);
        if (error || !egl_cgl->pixel_format_3_2_core || n == 0) {
            YAGL_LOG_ERROR("CGLChoosePixelFormat failed to find formats for 3_2_core attrs");
            goto fail;
        }
    }

    egl_cgl->base.display_open = &yagl_egl_cgl_display_open;
    egl_cgl->base.display_close = &yagl_egl_cgl_display_close;
    egl_cgl->base.config_enum = &yagl_egl_cgl_config_enum;
    egl_cgl->base.config_cleanup = &yagl_egl_cgl_config_cleanup;
    egl_cgl->base.pbuffer_surface_create = &yagl_egl_cgl_pbuffer_surface_create;
    egl_cgl->base.pbuffer_surface_destroy = &yagl_egl_cgl_pbuffer_surface_destroy;
    egl_cgl->base.context_create = &yagl_egl_cgl_context_create;
    egl_cgl->base.context_destroy = &yagl_egl_cgl_context_destroy;
    egl_cgl->base.make_current = &yagl_egl_cgl_make_current;
    egl_cgl->base.destroy = &yagl_egl_cgl_destroy;

    YAGL_LOG_FUNC_EXIT(NULL);

    return &egl_cgl->base;

fail:
    yagl_egl_driver_cleanup(&egl_cgl->base);
    g_free(egl_cgl);

    YAGL_LOG_FUNC_EXIT(NULL);

    return NULL;
}

void *yagl_dyn_lib_get_ogl_procaddr(struct yagl_dyn_lib *dyn_lib,
                                    const char *sym_name)
{
    return yagl_dyn_lib_get_sym(dyn_lib, sym_name);
}
