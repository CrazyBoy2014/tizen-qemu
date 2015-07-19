/*
 * MARU display driver
 *
 * Copyright (C) 2011 - 2013 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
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


#include <png.h>
#include "emulator.h"
#include "maru_display.h"
#include "maru_display_processing.h"
#include "debug_ch.h"

MULTI_DEBUG_CHANNEL(tizen, display);

MaruScreenShot *screenshot;

static MaruDisplayChangeListener *mdcl;

static void maru_display_fini(void)
{
    INFO("fini qemu display\n");

    g_free(screenshot);

    if (mdcl->fini) {
        mdcl->fini();
    }

    g_free(mdcl);
}

static void maru_display_notify_exit(Notifier *notifier, void *data)
{
    maru_display_fini();
}

static Notifier maru_display_exit = { .notify = maru_display_notify_exit };

void maru_display_early_init(DisplayType display_type)
{
    switch (display_type) {
#ifdef CONFIG_QT
    case DT_MARU_QT_ONSCREEN:
        INFO("Display Type: Qt5 Onscreen\n");
        maru_qt5_display_early_init(true);
        break;
    case DT_MARU_QT_OFFSCREEN:
        INFO("Display Type: Qt5 Offscreen\n");
        maru_qt5_display_early_init(false);
        break;
#endif
    default:
        break;
    }
}

// FIXME
#ifdef SDL_THREAD
QemuMutex sdl_mutex;
#endif
void maru_display_init(DisplayState *ds, DisplayType display_type,
                       int full_screen)
{
    INFO("init qemu display\n");

    mdcl = g_new0(MaruDisplayChangeListener, 1);

    switch (display_type) {
#ifdef CONFIG_JAVA_UI
 #ifdef CONFIG_SDL
    case DT_MARU_SDL:
        INFO("Display Type: SDL\n");
        maru_sdl_pre_init(mdcl);
        break;
 #endif
 #ifdef CONFIG_USE_SHM
    case DT_MARU_SHM:
        INFO("Display Type: SHM\n");
        maru_shm_pre_init(mdcl);
        break;
 #endif
#endif
#ifdef CONFIG_QT
    case DT_MARU_QT_ONSCREEN:
    case DT_MARU_QT_OFFSCREEN:
 #ifdef SDL_THREAD
        // FIXME
        qemu_mutex_init(&sdl_mutex);
 #endif

        maru_qt5_display_init(mdcl, full_screen);
        break;
#endif
    default:
        ERR("can not enter here.\n");
        /* can not enter here... */
        break;
    }

    screenshot = g_new0(MaruScreenShot, 1);
    screenshot->pixels = NULL;
    screenshot->request = false;
    screenshot->ready = false;

    emulator_add_exit_notifier(&maru_display_exit);
}

void maru_display_resize(void)
{
    if (mdcl->resize) {
        mdcl->resize();
    }
}

void maru_display_update(void)
{
    if (mdcl->update) {
        mdcl->update();
    }
}

void maru_display_set_invalidate(bool on)
{
    if (mdcl->set_invalidate) {
        mdcl->set_invalidate(on);
    }
}

void maru_display_set_interpolation(bool on)
{
    if (mdcl->set_interpolation) {
        mdcl->set_interpolation(on);
    }
}

void maru_ds_surface_init(uint64 swt_handle,
                          unsigned int display_width,
                          unsigned int display_height,
                          bool blank_guide)
{
    if (mdcl->surface_init) {
        mdcl->surface_init(swt_handle, display_width,
                           display_height, blank_guide);
    }
}

MaruScreenShot *get_screenshot(void)
{
    return screenshot;
}

/* save_screenshot() implemented in maruskin_operation.c */
