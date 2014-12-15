/*
 * Image Processing
 *
 * Copyright (C) 2011 - 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Jinhyung Jo <jinhyung.jo@samsung.com>
 * GiWoong Kim <giwoong.kim@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
 * SangHo Park <sangho1206.park@samsung.com>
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


#include "maru_sdl_processing.h"
#include "debug_ch.h"

MULTI_DEBUG_CHANNEL(tizen, sdl_processing);


SDL_Surface *maru_do_pixman_scale(SDL_Surface *rz_src,
                                  SDL_Surface *rz_dst,
                                  pixman_filter_t filter)
{
    pixman_image_t *src = NULL;
    pixman_image_t *dst = NULL;
    double sx = 0;
    double sy = 0;
    pixman_transform_t matrix;
    struct pixman_f_transform matrix_f;

    SDL_LockSurface(rz_src);
    SDL_LockSurface(rz_dst);

    src = pixman_image_create_bits(PIXMAN_a8r8g8b8,
        rz_src->w, rz_src->h, rz_src->pixels, rz_src->w * 4);
    dst = pixman_image_create_bits(PIXMAN_a8r8g8b8,
        rz_dst->w, rz_dst->h, rz_dst->pixels, rz_dst->w * 4);

    sx = (double)rz_src->w / (double)rz_dst->w;
    sy = (double)rz_src->h / (double)rz_dst->h;
    pixman_f_transform_init_identity(&matrix_f);
    pixman_f_transform_scale(&matrix_f, NULL, sx, sy);
    pixman_transform_from_pixman_f_transform(&matrix, &matrix_f);
    pixman_image_set_transform(src, &matrix);
    pixman_image_set_filter(src, filter, NULL, 0);
    pixman_image_composite(PIXMAN_OP_SRC, src, NULL, dst,
                           0, 0, 0, 0, 0, 0,
                           rz_dst->w, rz_dst->h);

    pixman_image_unref(src);
    pixman_image_unref(dst);

    SDL_UnlockSurface(rz_src);
    SDL_UnlockSurface(rz_dst);

    return rz_dst;
}

SDL_Surface *maru_do_pixman_rotate(SDL_Surface *rz_src,
                                   SDL_Surface *rz_dst,
                                   int angle)
{
    pixman_image_t *src = NULL;
    pixman_image_t *dst = NULL;
    pixman_transform_t matrix;
    struct pixman_f_transform matrix_f;

    SDL_LockSurface(rz_src);
    SDL_LockSurface(rz_dst);

    src = pixman_image_create_bits(PIXMAN_a8r8g8b8,
        rz_src->w, rz_src->h, rz_src->pixels, rz_src->w * 4);
    dst = pixman_image_create_bits(PIXMAN_a8r8g8b8,
        rz_dst->w, rz_dst->h, rz_dst->pixels, rz_dst->w * 4);

    pixman_f_transform_init_identity(&matrix_f);
    switch(angle) {
        case 0:
            pixman_f_transform_rotate(&matrix_f, NULL, 1.0, 0.0);
            pixman_f_transform_translate(&matrix_f, NULL, 0.0, 0.0);
            break;
        case 90:
            pixman_f_transform_rotate(&matrix_f, NULL, 0.0, 1.0);
            pixman_f_transform_translate(&matrix_f, NULL,
                                         (double)rz_dst->h, 0.0);
            break;
        case 180:
            pixman_f_transform_rotate(&matrix_f, NULL, -1.0, 0.0);
            pixman_f_transform_translate(&matrix_f, NULL,
                                         (double)rz_dst->w, (double)rz_dst->h);
            break;
        case 270:
            pixman_f_transform_rotate(&matrix_f, NULL, 0.0, -1.0);
            pixman_f_transform_translate(&matrix_f, NULL,
                                         0.0, (double)rz_dst->w);
            break;
        default:
            ERR("Not supported angle factor (angle=%d)\n", angle);
            break;
    }
    pixman_transform_from_pixman_f_transform(&matrix, &matrix_f);
    pixman_image_set_transform(src, &matrix);
    pixman_image_composite(PIXMAN_OP_SRC, src, NULL, dst,
                           0, 0, 0, 0, 0, 0,
                           rz_dst->w, rz_dst->h);

    pixman_image_unref(src);
    pixman_image_unref(dst);

    SDL_UnlockSurface(rz_src);
    SDL_UnlockSurface(rz_dst);

    return rz_dst;
}

void draw_image(SDL_Surface *screen, SDL_Surface *image)
{
    if (screen == NULL || image == NULL) {
        return;
    }

    int dst_x = 0; int dst_y = 0;
    int dst_w = 0; int dst_h = 0;

    int margin_w = screen->w - image->w;
    int margin_h = screen->h - image->h;

    if (margin_w < 0 || margin_h < 0) {
        /* guide image scaling */
        int margin = (margin_w < margin_h)? margin_w : margin_h;
        dst_w = image->w + margin;
        dst_h = image->h + margin;

        SDL_Surface *scaled_image = SDL_CreateRGBSurface(
                SDL_SWSURFACE, dst_w, dst_h,
                image->format->BitsPerPixel,
                image->format->Rmask, image->format->Gmask,
                image->format->Bmask, image->format->Amask);

        scaled_image = maru_do_pixman_scale(
                image, scaled_image, PIXMAN_FILTER_BEST);

        dst_x = (screen->w - dst_w) / 2;
        dst_y = (screen->h - dst_h) / 2;
        SDL_Rect dst_rect = { dst_x, dst_y, dst_w, dst_h };

        SDL_BlitSurface(scaled_image, NULL, screen, &dst_rect);
        SDL_UpdateRect(screen, 0, 0, 0, 0);

        SDL_FreeSurface(scaled_image);
    } else {
        dst_w = image->w;
        dst_h = image->h;
        dst_x = (screen->w - dst_w) / 2;
        dst_y = (screen->h - dst_h) / 2;
        SDL_Rect dst_rect = { dst_x, dst_y, dst_w, dst_h };

        SDL_BlitSurface(image, NULL, screen, &dst_rect);
        SDL_UpdateRect(screen, 0, 0, 0, 0);
    }
}
