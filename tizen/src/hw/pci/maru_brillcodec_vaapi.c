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

#include "maru_brillcodec_plugin.h"

#define SURFACE_COUNT   20
#define PROFILE         VAProfileH264High

static VASurfaceID pi_surface_id[SURFACE_COUNT];
static VAImage image;

static int create_surfaces(AVCodecContext *ctx, void *va_display, int i_width, int i_height )
{
    assert( i_width > 0 && i_height > 0 );

    VAConfigID i_config_id;
    VAProfile i_profile = PROFILE;

    /* Create a VA configuration */
    VAConfigAttrib attrib;
    memset( &attrib, 0, sizeof(attrib) );
    attrib.type = VAConfigAttribRTFormat;
    if( vaGetConfigAttributes( va_display,
                               i_profile, VAEntrypointVLD, &attrib, 1 ) )
        goto error;

    /* Not sure what to do if not, I don't have a way to test */
    if( (attrib.value & VA_RT_FORMAT_YUV420) == 0 )
        goto error;
    if( vaCreateConfig( va_display,
                        i_profile, VAEntrypointVLD, &attrib, 1, &i_config_id ) )
    {
        goto error;
    }

    /* */
//    int image_id = VA_INVALID_ID;
    VAContextID i_context_id = VA_INVALID_ID;

    /* Create surfaces */
    if (vaCreateSurfaces(va_display, VA_RT_FORMAT_YUV420, i_width, i_height,
                          pi_surface_id, SURFACE_COUNT, NULL, 0)) {
        goto error;
    }

    /* Create a context */
    if (vaCreateContext(va_display, i_config_id,
                         i_width, i_height, VA_PROGRESSIVE,
                         pi_surface_id, SURFACE_COUNT, &i_context_id)) {
        goto error;
    }

#if 0
    /* Find and create a supported image chroma */
    int i_fmt_count = vaMaxNumImageFormats( va_display );
    VAImageFormat *p_fmt = calloc( i_fmt_count, sizeof(*p_fmt) );
    if( !p_fmt )
        goto error;

    if( vaQueryImageFormats( va_display, p_fmt, &i_fmt_count ) )
    {
        free( p_fmt );
        goto error;
    }

    VAImage test_image;
    vlc_fourcc_t  deriveImageFormat = 0;
    if(vaDeriveImage(va_display, pi_surface_id[0], &test_image) == VA_STATUS_SUCCESS)
    {
        sys->b_supports_derive = true;
        deriveImageFormat = test_image.format.fourcc;
        vaDestroyImage(sys->p_display, test_image.image_id);
    }
#endif
    int i_fmt_count = vaMaxNumImageFormats( va_display );
    VAImageFormat *p_fmt = calloc(i_fmt_count, sizeof(*p_fmt));
    if (!p_fmt) {
        goto error;
    }

    if( vaQueryImageFormats( va_display, p_fmt, &i_fmt_count ) )
    {
        free( p_fmt );
        goto error;
    }

    int i;
    for (i = 0; i < i_fmt_count; ++i) {
        if( p_fmt[i].fourcc == VA_FOURCC_YV12) {
            if( vaCreateImage( va_display, &p_fmt[i], i_width, i_height, &image ) ) {
                goto error;
            }
        }
    }

#if 0
    vlc_fourcc_t  i_chroma = 0;
    int nv12support = -1;
    for( int i = 0; i < i_fmt_count; i++ )
    {
        if( p_fmt[i].fourcc == VA_FOURCC_YV12 ||
            p_fmt[i].fourcc == VA_FOURCC_IYUV ||
            p_fmt[i].fourcc == VA_FOURCC_NV12 )
        {
            if( vaCreateImage(  sys->p_display, &p_fmt[i], i_width, i_height, &sys->image ) )
            {
                sys->image.image_id = VA_INVALID_ID;
                continue;
            }
            /* Validate that vaGetImage works with this format */
            if( vaGetImage( sys->p_display, pi_surface_id[0],
                            0, 0, i_width, i_height,
                            sys->image.image_id) )
            {
                vaDestroyImage( sys->p_display, sys->image.image_id );
                sys->image.image_id = VA_INVALID_ID;
                continue;
            }

            if( p_fmt[i].fourcc == VA_FOURCC_NV12 )
            {
                /* Mark NV12 as supported, but favor other formats first */
                nv12support = i;
                vaDestroyImage( sys->p_display, sys->image.image_id );
                sys->image.image_id = VA_INVALID_ID;
                continue;
            }
            i_chroma = VLC_CODEC_YV12;
            break;
        }
    }
    if( !i_chroma && nv12support >= 0 )
    {
        /* only nv12 is supported, so use that format */
        if( vaCreateImage(  sys->p_display, &p_fmt[nv12support], i_width, i_height, &sys->image ) )
        {
            sys->image.image_id = VA_INVALID_ID;
        }
        i_chroma = VLC_CODEC_YV12;
    }
    else if( sys->b_supports_derive && deriveImageFormat != sys->image.format.fourcc )
    {
        /* only use vaDerive if it's giving us a format we handle natively */
        sys->b_supports_derive = false;
    }

    free( p_fmt );
    if( !i_chroma )
        goto error;
    *pi_chroma = i_chroma;

    if(sys->b_supports_derive)
    {
        vaDestroyImage( sys->p_display, sys->image.image_id );
        sys->image.image_id = VA_INVALID_ID;
    }

    if( unlikely(CopyInitCache( &sys->image_cache, i_width )) )
        goto error;
#endif

    /* Setup the ffmpeg hardware context */
    struct vaapi_context *hw_context = g_malloc0(sizeof(struct vaapi_context));
    ctx->hwaccel_context = hw_context;

    hw_context->display    = va_display;
    hw_context->config_id  = i_config_id;
    hw_context->context_id = i_context_id;

    return 0;

error:
//    DestroySurfaces( sys );
    printf("printfOR !!!!\n");
    return -1;
}

void * va_display;
static bool setup(AVCodecContext *ctx, int i_width, int i_height) {
    Display *display = XOpenDisplay(NULL);
    if(!display)
    {
        printf("could not connect to x server\n");
    }

//    void *va_display = vaGetDisplay(display);
    va_display = vaGetDisplay(display);

    if(!va_display)
    {
        printf("Could not get a VAAPI device\n");
    }

    int major, minor;

    if(vaInitialize(va_display, &major, &minor))
    {
        printf("Failed to initialize the VAAPI device\n");
    }

    if(create_surfaces(ctx, va_display, i_width, i_height)) {
        printf("Failed to initialize the VAAPI device\n");
    }

    return true;
}

static void CopyPlane(uint8_t *dst,
                      const uint8_t *src, size_t src_pitch,
                      unsigned width, unsigned height)
{
    unsigned int y;
    for (y = 0; y < height; y++) {
        memcpy(dst, src, width);
        src += src_pitch;
        dst += src_pitch;
    }
}

static void CopyFromYv12(uint8_t *dst[3],
                             uint8_t *src[3], size_t src_pitch[3],
                             unsigned width, unsigned height)
{
     CopyPlane(dst[0],
               src[0], src_pitch[0], width, height);
     CopyPlane(dst[1],
               src[2], src_pitch[2], width / 2, height / 2);
     CopyPlane(dst[2],
               src[1], src_pitch[1], width / 2, height / 2);
}

static int extract(AVFrame *src, void* dst)
{
    VASurfaceID i_surface_id = (VASurfaceID)(uintptr_t)src->data[3];

#if VA_CHECK_VERSION(0,31,0)
    if( vaSyncSurface( va_display, i_surface_id ) )
#else
#error
#endif
    {
        return -1;
    }

    if(false) //sys->b_supports_derive)
    {
        if(vaDeriveImage(va_display, i_surface_id, &image) != VA_STATUS_SUCCESS)
        {
            return -1;
        }
    }
    else
    {
        if( vaGetImage( va_display, i_surface_id,
                        0, 0, src->width, src->height,
                        image.image_id) )
        {
            return -1;
        }
    }

    void *p_base;
    if( vaMapBuffer( va_display, image.buf, &p_base ) )
    {
        return -1;
    }

    const uint32_t i_fourcc = image.format.fourcc;
    if( i_fourcc == VA_FOURCC_YV12 ||
        i_fourcc == VA_FOURCC_IYUV )
    {
        bool b_swap_uv = i_fourcc == VA_FOURCC_IYUV;
        uint8_t *pp_plane[3];
        size_t  pi_pitch[3];
        int i;

        for( i = 0; i < 3; i++ )
        {
            const int i_src_plane = (b_swap_uv && i != 0) ?  (3 - i) : i;
            pp_plane[i] = (uint8_t*)p_base + image.offsets[i_src_plane];
            pi_pitch[i] = image.pitches[i_src_plane];
        }
        uint8_t *dst2[4];
        av_image_fill_pointers(dst2, PIX_FMT_YUV420P, src->height, dst, (const int *)pi_pitch);
        CopyFromYv12( dst2, pp_plane, pi_pitch,
                      src->width,
                      src->height);
    }
    else
    {
        return -1;
    }

    if( vaUnmapBuffer( va_display, image.buf) )
    {
        return -1;
    }

/*
    if(sys->b_supports_derive)
    {
        vaDestroyImage( sys->p_display, sys->image.image_id );
        sys->image.image_id = VA_INVALID_ID;
    }
*/
    return 0;
}

//FIXME
static bool is_occupied[SURFACE_COUNT];

static int get_surface( struct AVCodecContext *p_context,
                               AVFrame *frame)
{
    int i;
    for (i = 0; i < SURFACE_COUNT; ++i) {
        if (is_occupied[i]) continue;
        break;
    }

    frame->data[0] = (void *)(uintptr_t)pi_surface_id[0];

    frame->data[3] = frame->data[0];
    frame->type = FF_BUFFER_TYPE_USER;
    frame->opaque = (void *)&is_occupied[i];
    *((bool *)frame->opaque) = true;

    return 0;
}

static void release_surface( struct AVCodecContext *p_context,
                                    AVFrame *frame)
{
    int i;
    for( i = 0; i < 4; i++ )
        frame->data[i] = NULL;

    *((bool *)frame->opaque) = false;
}


static void vaapi_extract(void *dst, void *src, size_t size) {
    extract((AVFrame *)src, dst);
}

static void release(void *buf) {}

static DataHandler vaapi_video_decode_data_handler = {
    .get_data = vaapi_extract,
    .release = release,
};

CodecPlugin vaapi_plugin = {
    .pix_fmt = PIX_FMT_VAAPI_VLD,
    .setup = setup,
    .get_buffer = get_surface,
    .release_buffer = release_surface,
    .video_decode_data_handler = &vaapi_video_decode_data_handler,
};
