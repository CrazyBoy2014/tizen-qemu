/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * SeokYeon Hwang <syeon.hwang@samsung.com>
 * Sangho Park <sangho1206.park@samsung.com>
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

#include "ui/console.h"
#include "emul_state.h"
#include "maru_display.h"
#include "qt5_supplement.h"
#include "hw/pci/maru_brightness.h"

extern QemuMutex sdl_mutex;
extern QemuCond sdl_cond;

/* static Notifier mouse_mode_notifier; */
static int qt5_num_outputs;

static struct qt5_state {
    DisplayChangeListener dcl;
    DisplaySurface *surface;

    int idx;
} *qt5_console;

void qt5_graphic_hw_invalidate(void)
{
    graphic_hw_invalidate(NULL);
}

void qt5_graphic_hw_update(void)
{
    graphic_hw_update(NULL);
}

int qt5_graphic_hw_display(void)
{
    console_ch_t displayed = 0;
    graphic_hw_text_update(NULL, &displayed);
    return displayed;
}

static void qt5_update(DisplayChangeListener *dcl,
                       int x, int y, int w, int h)
{
    DisplaySurface *surf = qemu_console_surface(dcl->con);
    if (!surf) {
        return;
    }

    composite_brightness_image(surf->image);

    qt5_update_internal(surface_data(surf),
                        surface_width(surf),
                        surface_height(surf));
}

static void qt5_switch(DisplayChangeListener *dcl,
                       DisplaySurface *new_surface)
{
}

static void qt5_refresh(DisplayChangeListener *dcl)
{
    graphic_hw_update(dcl->con);
    qt5_refresh_internal();
}

static void qt5_mouse_warp(DisplayChangeListener *dcl,
                           int x, int y, int on)
{
}

static void qt5_mouse_define(DisplayChangeListener *dcl,
                             QEMUCursor *c)
{
}

static const DisplayChangeListenerOps dcl_ops = {
    .dpy_name          = "qt5",
    .dpy_gfx_update    = qt5_update,
    .dpy_gfx_switch    = qt5_switch,
    .dpy_refresh       = qt5_refresh,
    .dpy_mouse_set     = qt5_mouse_warp,
    .dpy_cursor_define = qt5_mouse_define,
};

#ifdef CONFIG_DARWIN
void ns_run_in_event_loop(void (*func)());
void ns_run_in_event_loop_with_bool(void (*func)(bool bArg), bool isTrue);
void set_application_icon(char *path);
#endif

void maru_qt5_display_early_init(bool isOnscreen)
{
#ifdef CONFIG_DARWIN
    ns_run_in_event_loop_with_bool(&qt5_early_prepare, isOnscreen);

    /* set emulator icon */
#define ICON_RESOURCE_PATH "../icons/"
#define ICON_FILE_NAME "emulator_icon.ico"
    const int path_len = strlen(get_bin_path()) +
        strlen(ICON_RESOURCE_PATH) + strlen(ICON_FILE_NAME) + 1;

    char *icon_path = g_malloc0(sizeof(char) * path_len);
    snprintf(icon_path, path_len, "%s%s%s",
        get_bin_path(), ICON_RESOURCE_PATH, ICON_FILE_NAME);
    fprintf(stdout, "application icon path : %s\n", icon_path);

    set_application_icon(icon_path);
    g_free(icon_path);
#else
    qt5_early_prepare(isOnscreen);
#endif
}

void maru_qt5_display_quit(void)
{
    if (qt5_console) {
        g_free(qt5_console);
        qt5_console = NULL;
    }
}

void maru_qt5_display_init(MaruDisplayChangeListener *mdcl, int full_screen)
{
    int i;
#ifdef SDL_THREAD
    qemu_mutex_init(&sdl_mutex);
    qemu_cond_init(&sdl_cond);
#endif

    /* prepare gui */
#ifdef CONFIG_DARWIN
    ns_run_in_event_loop(&qt5_prepare);
#else
    qt5_prepare();
#endif

    for (i = 0;; i++) {
        QemuConsole *con = qemu_console_lookup_by_index(i);
        if (!con || !qemu_console_is_graphic(con)) {
            break;
        }
    }
    qt5_num_outputs = i;
    qt5_console = g_new0(struct qt5_state, qt5_num_outputs);
    for (i = 0; i < qt5_num_outputs; i++) {
        QemuConsole *con = qemu_console_lookup_by_index(i);
        qt5_console[i].dcl.ops = &dcl_ops;
        qt5_console[i].dcl.con = con;
        register_displaychangelistener(&qt5_console[i].dcl);
        qt5_console[i].idx = i;
    }
    //mdcl->fini = maru_qt5_display_quit;

    if (full_screen) {
        /* TODO */
    }
    atexit(qt5_destroy);

    /* TODO
    mouse_mode_notifier.notify = qt2_mouse_mode_change;
    qemu_add_mouse_mode_change_notifier(&mouse_mode_notifier);
    */

    /* TODO: cursor control */
}
