/*
 * Multi-touch point drawing
 *
 * Copyright (C) 2011 - 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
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


#include <math.h>
#include <glib.h>
#include <SDL.h>
#include "maru_finger.h"
#include "emul_state.h"
#include "debug_ch.h"

MULTI_DEBUG_CHANNEL(qemu, maru_finger);


/* ===== Reference: http://content.gpwiki.org/index.php/SDL:Tutorials:Drawing_and_Filling_Circles ===== */

/*
* This is a 32-bit pixel function created with help from this
* website: http://www.libsdl.org/intro.en/usingvideo.html
*
* You will need to make changes if you want it to work with
* 8-, 16- or 24-bit surfaces.  Consult the above website for
* more information.
*/
static void sdl_set_pixel(SDL_Surface *surface, int x, int y, Uint32 pixel)
{
   Uint8 *target_pixel = (Uint8 *)surface->pixels + y * surface->pitch + x * 4;
   *(Uint32 *)target_pixel = pixel;
}

/*
* This is an implementation of the Midpoint Circle Algorithm
* found on Wikipedia at the following link:
*
*   http://en.wikipedia.org/wiki/Midpoint_circle_algorithm
*
* The algorithm elegantly draws a circle quickly, using a
* set_pixel function for clarity.
*/
static void sdl_draw_circle(SDL_Surface *surface,
    int cx, int cy, int radius, Uint32 pixel)
{
   int error = -radius;
   int x = radius;
   int y = 0;

   while (x >= y) {
       sdl_set_pixel(surface, cx + x, cy + y, pixel);
       sdl_set_pixel(surface, cx + y, cy + x, pixel);

       if (x != 0) {
           sdl_set_pixel(surface, cx - x, cy + y, pixel);
           sdl_set_pixel(surface, cx + y, cy - x, pixel);
       }

       if (y != 0) {
           sdl_set_pixel(surface, cx + x, cy - y, pixel);
           sdl_set_pixel(surface, cx - y, cy + x, pixel);
       }

       if (x != 0 && y != 0) {
           sdl_set_pixel(surface, cx - x, cy - y, pixel);
           sdl_set_pixel(surface, cx - y, cy - x, pixel);
       }

       error += y;
       ++y;
       error += y;

       if (error >= 0) {
           --x;
           error -= x;
           error -= x;
       }
   }
}

/*
* SDL_Surface 32-bit circle-fill algorithm without using trig
*
* While I humbly call this "Celdecea's Method", odds are that the
* procedure has already been documented somewhere long ago.  All of
* the circle-fill examples I came across utilized trig functions or
* scanning neighbor pixels.  This algorithm identifies the width of
* a semi-circle at each pixel height and draws a scan-line covering
* that width.
*
* The code is not optimized but very fast, owing to the fact that it
* alters pixels in the provided surface directly rather than through
* function calls.
*
* WARNING:  This function does not lock surfaces before altering, so
* use SDL_LockSurface in any release situation.
*/
static void sdl_fill_circle(SDL_Surface *surface,
    int cx, int cy, int radius, Uint32 pixel)
{
   /* Note that there is more to altering the bitrate of this
   * method than just changing this value.  See how pixels are
   * altered at the following web page for tips:
   *   http://www.libsdl.org/intro.en/usingvideo.html */

   const int bpp = 4;
   double dy;

   double r = (double)radius;

   for (dy = 1; dy <= r; dy += 1.0)
   {
       /* This loop is unrolled a bit, only iterating through half of the
       * height of the circle.  The result is used to draw a scan line and
       * its mirror image below it.
       * The following formula has been simplified from our original.  We
       * are using half of the width of the circle because we are provided
       * with a center and we need left/right coordinates. */

       double dx = floor(sqrt((2.0 * r * dy) - (dy * dy)));
       int x = cx - dx;

       /* Grab a pointer to the left-most pixel for each half of the circle */
       Uint8 *target_pixel_a = (Uint8 *)surface->pixels +
           ((int)(cy + r - dy)) * surface->pitch + x * bpp;

       Uint8 *target_pixel_b = (Uint8 *)surface->pixels +
            ((int)(cy - r + dy)) * surface->pitch + x * bpp;

       for ( ; x <= cx + dx; x++)
       {
           *(Uint32 *)target_pixel_a = pixel;
           *(Uint32 *)target_pixel_b = pixel;
           target_pixel_a += bpp;
           target_pixel_b += bpp;
       }
   }
}

/* ==================================================================================================== */

void init_multi_touch_state(void)
{
    int i;
    MultiTouchState* mts = get_emul_multi_touch_state();
    FingerPoint *finger = NULL;

    INFO("multi-touch state initialization\n");

    mts->multitouch_enable = 0;

    mts->finger_cnt_max = get_emul_max_touch_point();
    if (mts->finger_cnt_max > MAX_FINGER_CNT) {
        mts->finger_cnt_max = MAX_FINGER_CNT;
        set_emul_max_touch_point(mts->finger_cnt_max);
    }
    INFO("maxTouchPoint : %d\n", get_emul_max_touch_point());

    mts->finger_cnt = 0;

    if (mts->finger_slot != NULL) {
        g_free(mts->finger_slot);
        mts->finger_slot = NULL;
    }
    mts->finger_slot =
        (FingerPoint *) g_malloc0(sizeof(FingerPoint) * mts->finger_cnt_max);

    for (i = 0; i < mts->finger_cnt_max; i++) {
        finger = get_finger_point_from_slot(i);
        if (finger != NULL) {
            finger->origin_x = finger->origin_y = -1;
            finger->x = finger->y = -1;
        }
    }

    mts->finger_point_size = DEFAULT_FINGER_POINT_SIZE;
    int finger_point_size_half = mts->finger_point_size / 2;
    mts->finger_point_color = DEFAULT_FINGER_POINT_COLOR;
    mts->finger_point_outline_color = DEFAULT_FINGER_POINT_OUTLINE_COLOR;

    /* create finger point surface */
    Uint32 rmask, gmask, bmask, amask;
#ifdef HOST_WORDS_BIGENDIAN
    rmask = 0xff000000;
    gmask = 0x00ff0000;
    bmask = 0x0000ff00;
    amask = 0x000000ff;
#else
    rmask = 0x000000ff;
    gmask = 0x0000ff00;
    bmask = 0x00ff0000;
    amask = 0xff000000;
#endif

    SDL_Surface *point = SDL_CreateRGBSurface(SDL_SRCALPHA | SDL_HWSURFACE,
        mts->finger_point_size + 2, mts->finger_point_size + 2,
        get_emul_sdl_bpp(), rmask, gmask, bmask, amask);

    /* finger point circle */
    sdl_fill_circle(point, finger_point_size_half, finger_point_size_half,
        finger_point_size_half, mts->finger_point_color);

    /* finger point circle outline */
    sdl_draw_circle(point, finger_point_size_half, finger_point_size_half,
        finger_point_size_half, mts->finger_point_outline_color);

    mts->finger_point_surface = (void *)point;
}

void set_multi_touch_enable(int mode)
{
    get_emul_multi_touch_state()->multitouch_enable = mode;
}

int get_multi_touch_enable(void)
{
    return get_emul_multi_touch_state()->multitouch_enable;
}

int get_finger_cnt(void)
{
    return get_emul_multi_touch_state()->finger_cnt;
}

int update_finger_point(int index, int origin_x, int origin_y, int x, int y)
{
    FingerPoint *finger = get_finger_point_from_slot(index);
    if (finger != NULL) {
        if (finger->id == 0) {
            /* add new finger point */
            add_new_finger_point(index, origin_x, origin_y, x, y);
        } else {
            /* update */
            finger->origin_x = origin_x;
            finger->origin_y = origin_y;
            finger->x = x;
            finger->y = y;
        }
    }

    return get_finger_cnt();
}

int add_new_finger_point(int index, int origin_x, int origin_y, int x, int y)
{
    FingerPoint *finger = get_finger_point_from_slot(index);
    if (finger != NULL) {
        finger->id = index + 1;
        finger->origin_x = origin_x;
        finger->origin_y = origin_y;
        finger->x = x;
        finger->y = y;

        get_emul_multi_touch_state()->finger_cnt++;

        INFO("id %d finger point added\n", finger->id);
    }

    return get_finger_cnt();
}

int remove_finger_point(int index)
{
    FingerPoint *finger = get_finger_point_from_slot(index);
    if (finger != NULL && finger->id != 0) {
        INFO("id %d finger point removed\n", finger->id);

        get_emul_multi_touch_state()->finger_cnt--;

        finger->id = 0;
        finger->origin_x = finger->origin_y = finger->x = finger->y = -1;
    }

    return get_finger_cnt();
}

FingerPoint *get_finger_point_from_slot(int index)
{
    MultiTouchState *mts = get_emul_multi_touch_state();

    /* validation for slot index */
    if (index < 0 || index >= mts->finger_cnt_max) {
        WARN("invalid index : %d\n", index);
        return NULL;
    }

    return &(mts->finger_slot[index]);
}

static bool _calculate_origin_coordinates(
    int scaled_display_w, int scaled_display_h,
    double scale_factor, int rotaton_type, FingerPoint *finger)
{
    int point_x = 0, point_y = 0;
    int rotated_point_x = 0, rotated_point_y = 0;
    int flag = 0;

    rotated_point_x = point_x = (int)(finger->x * scale_factor);
    rotated_point_y = point_y = (int)(finger->y * scale_factor);

    if (rotaton_type == ROTATION_LANDSCAPE) {
        rotated_point_x = point_y;
        rotated_point_y = scaled_display_w - point_x;
    } else if (rotaton_type == ROTATION_REVERSE_PORTRAIT) {
        rotated_point_x = scaled_display_w - point_x;
        rotated_point_y = scaled_display_h - point_y;
    } else if (rotaton_type == ROTATION_REVERSE_LANDSCAPE) {
        rotated_point_x = scaled_display_h - point_y;
        rotated_point_y = point_x;
    }

    if (finger->origin_x != rotated_point_x) {
        finger->origin_x = rotated_point_x;
        flag = 1;
    }
    if (finger->origin_y != rotated_point_y) {
        finger->origin_y = rotated_point_y;
        flag = 1;
    }

    if (flag != 0) {
        return true;
    }

    return false;
}

int rearrange_finger_points(int resolution_w, int resolution_h,
    double scale_factor, int rotaton_type)
{
    int i = 0;
    int count = 0;
    MultiTouchState *mts = get_emul_multi_touch_state();
    FingerPoint *finger = NULL;

    if (mts->multitouch_enable == 0) {
        return 0;
    }

    resolution_w *= scale_factor;
    resolution_h *= scale_factor;

    for (i = 0; i < mts->finger_cnt; i++) {
        finger = get_finger_point_from_slot(i);
        if (finger != NULL && finger->id != 0) {
            if (_calculate_origin_coordinates(resolution_w, resolution_h,
                scale_factor, rotaton_type, finger) == true) {
                count++;
            }
        }
    }

    return count;
}

void clear_finger_slot(void)
{
    int i = 0;
    MultiTouchState *mts = get_emul_multi_touch_state();
    FingerPoint *finger = NULL;

    set_multi_touch_enable(0);
    INFO("clear multi-touch\n");

    for (i = 0; i < mts->finger_cnt; i++) {
        finger = get_finger_point_from_slot(i);
        if (finger != NULL) {
            finger->id = 0;
            finger->origin_x = finger->origin_y = finger->x = finger->y = -1;
        }
    }

    mts->finger_cnt = 0;
}

void cleanup_multi_touch_state(void)
{
    MultiTouchState *mts = get_emul_multi_touch_state();
    SDL_Surface *point = (SDL_Surface *)mts->finger_point_surface;

    clear_finger_slot();
    g_free(mts->finger_slot);

    mts->finger_point_surface = NULL;
    SDL_FreeSurface(point);
}

