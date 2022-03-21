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

#include "emulator_common.h"
#include "emul_state.h"
#include "qt5.h"
#include "qt5_supplement.h"
#include "ui/console.h"
#include "hw/pci/maru_brightness.h"
#include "resource/ui_strings.h"

#ifdef CONFIG_DARWIN
#include "ns_event.h"
#endif

#include "util/new_debug_ch.h"

DECLARE_DEBUG_CHANNEL(qt5_console);

static int qt5_num_outputs;

// only for informing HW specification
static int pixel_density_dpi;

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
    struct qt5_state *con = container_of(dcl, struct qt5_state, dcl);

    assert(con->surface);

    composite_brightness_image(con->surface->image);

    qt5_update_internal(surface_data(con->surface),
                        surface_width(con->surface),
                        surface_height(con->surface));
}

static void qt5_switch(DisplayChangeListener *dcl,
                       DisplaySurface *new_surface)
{
    struct qt5_state *con = container_of(dcl, struct qt5_state, dcl);

    if (con->surface &&
            (surface_width(con->surface) != surface_width(new_surface) ||
             surface_height(con->surface) != surface_height(new_surface))) {
        // TODO: we should adjust display size.
        // We should warn to user since we can not adjust display size now.
        LOG_WARNING("display size is changed.\n");
    }

    con->surface = new_surface;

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

static void maru_early_qt5_display_init(DisplayOptions *opts)
{
#ifdef CONFIG_DARWIN
    ns_run_in_event_loop_with_bool(&qt5_early_prepare, opts->u.maru_qt.rendering);

    /* set emulator icon */
    const int path_len = strlen(get_bin_path()) +
        strlen(SDK_EMULATOR_ICONS_PATH) + strlen(EMULATOR_ICON_FILE) + 1;

    char *icon_path = g_malloc0(sizeof(char) * path_len);
    snprintf(icon_path, path_len, "%s%s%s",
        get_bin_path(), SDK_EMULATOR_ICONS_PATH, EMULATOR_ICON_FILE);
    LOG_TRACE("application icon path: %s\n", icon_path);

    set_application_icon(icon_path);
    g_free(icon_path);
#else
    qt5_early_prepare(opts->u.maru_qt.rendering);
#endif

    if (opts->u.maru_qt.rendering) {
        LOG_INFO("Display Type: QT5 Onscreen\n");
    } else {
        LOG_INFO("Display Type: QT5 Offscreen\n");
    }
}

// should be called before exit main()
void maru_qt5_display_fini(void)
{
    if (qt5_console) {
        g_free(qt5_console);
        qt5_console = NULL;
    }
    qt5_destroy();
}

void set_display_pixel_density(int dpi)
{
    LOG_INFO("display density: %d\n", dpi);

    pixel_density_dpi = dpi;
}

int get_display_pixel_density(void)
{
    return pixel_density_dpi;
}

void maru_qt5_set_force_legacy(bool isLegacy)
{
    qt5_set_force_legacy(isLegacy);
}

static void maru_qt5_display_init(DisplayState *ds, DisplayOptions *opts)
{
    int i;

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

    /* TODO
    if (opts->full_screen) {
        
    }

    mouse_mode_notifier.notify = qt2_mouse_mode_change;
    qemu_add_mouse_mode_change_notifier(&mouse_mode_notifier);
    */

    /* TODO: cursor control */
}

static QemuDisplay qemu_display_maru_qt5_app = {
    .type       = DISPLAY_TYPE_MARU_QT,
    .early_init = maru_early_qt5_display_init,
    .init       = maru_qt5_display_init,
};

static void register_maru_qt5_app(void)
{
    qemu_display_register(&qemu_display_maru_qt5_app);
}

type_init(register_maru_qt5_app);
