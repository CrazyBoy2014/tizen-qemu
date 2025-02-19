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

#include "qemu/osdep.h"
#include "ui/console.h"

#include "qt5.h"
#include "emul_state.h"
#include "qt5_supplement.h"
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

#ifdef CONFIG_OPENGL
    uint64_t gen;
    bool updated;
    ConsoleGLState *gls;
    QEMUGLContext ctx;
    bool is_scanout;
    uint32_t scanout_fbs[2];
    bool backing_y_0_top;
    uint32_t backing_width, backing_height;
#endif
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

#ifdef CONFIG_OPENGL
static void qt5_gl_update(DisplayChangeListener *dcl,
                       int x, int y, int w, int h)
{
    struct qt5_state *con = container_of(dcl, struct qt5_state, dcl);

    if (con->is_scanout)
        return;

    if (con->ctx)
        qt5_gl_make_context_current_internal(con->ctx);
    surface_gl_update_texture(con->gls, con->surface, x, y, w, h);
    con->updated = true;

    /* Note that, unlike non-GL, we do not call composite_brightness_image.
     * In this case, brightness rendering is the responsibility of the display. */
}

static void qt5_gl_switch(DisplayChangeListener *dcl,
                       DisplaySurface *new_surface)
{
    struct qt5_state *con = container_of(dcl, struct qt5_state, dcl);

    if (con->ctx)
        qt5_gl_make_context_current_internal(con->ctx);

    surface_gl_destroy_texture(NULL, con->surface);

    if (new_surface && !con->gls) {
        con->gls = console_gl_init_context();
    } else if (!new_surface && con->gls) {
        console_gl_fini_context(con->gls);
        con->gls = NULL;
        return;
    } else if (con->surface &&
            (surface_width(con->surface) != surface_width(new_surface) ||
             surface_height(con->surface) != surface_height(new_surface))) {
        // TODO: we should adjust display size.
        // We should warn to user since we can not adjust display size now.
        LOG_WARNING("display size is changed.\n");
    }

    con->surface = new_surface;
    con->gen += 1;
    // TODO: con->is_scanout?
    surface_gl_create_texture(con->gls, con->surface);
}

static void qt5_gl_refresh(DisplayChangeListener *dcl)
{
    struct qt5_state *con = container_of(dcl, struct qt5_state, dcl);

    if (con->ctx)
        qt5_gl_make_context_current_internal(con->ctx);

    graphic_hw_update(dcl->con);
    qt5_refresh_internal();
    if (con->surface && !con->is_scanout && con->updated) {
        bool should_free;
        con->surface->texture = qt5_gl_refresh_internal(con->surface->texture, surface_width(con->surface), surface_height(con->surface), con->gen, &should_free);
        if (should_free) {
            surface_gl_destroy_texture(con->gls, con->surface);
        }
        if (con->surface->texture == 0) {
            surface_gl_create_texture(con->gls, con->surface);
        }
        con->updated = false;
    }
}

static QEMUGLContext qt5_gl_create_context(DisplayChangeListener *dcl,
                                     QEMUGLParams *params)
{
    return qt5_gl_create_context_internal(params->major_ver, params->minor_ver);
}

static void qt5_gl_destroy_context(DisplayChangeListener *dcl, QEMUGLContext ctx)
{
    qt5_gl_destroy_context_internal(ctx);
}

static int qt5_gl_make_context_current(DisplayChangeListener *dcl,
                                 QEMUGLContext ctx)
{
    return qt5_gl_make_context_current_internal(ctx);
}

static QEMUGLContext qt5_gl_get_current_context(DisplayChangeListener *dcl)
{
    return qt5_gl_get_current_context_internal();
}

static void qt5_gl_scanout(DisplayChangeListener *dcl,
                     uint32_t backing_id, bool backing_y_0_top,
                     uint32_t backing_width, uint32_t backing_height,
                     uint32_t x, uint32_t y,
                     uint32_t w, uint32_t h)
{
    struct qt5_state *con = container_of(dcl, struct qt5_state, dcl);

    if (backing_id == 0) {
        con->is_scanout = false;
        return;
    }
    con->is_scanout = true;

    if (con->ctx)
        qt5_gl_make_context_current_internal(con->ctx);

    con->backing_y_0_top = backing_y_0_top;
    con->backing_width = backing_width;
    con->backing_height = backing_height;

    if (con->scanout_fbs[0] == 0) {
        // TODO: these leak?
        glGenFramebuffers(2, con->scanout_fbs);
    }

    glBindFramebuffer(GL_READ_FRAMEBUFFER, con->scanout_fbs[0]);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, con->scanout_fbs[1]);
    glFramebufferTexture2DEXT(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0_EXT,
                              GL_TEXTURE_2D, backing_id, 0);

}

static void qt5_gl_scanout_flush(DisplayChangeListener *dcl,
                           uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
    struct qt5_state *con = container_of(dcl, struct qt5_state, dcl);

    if (con->ctx)
        qt5_gl_make_context_current_internal(con->ctx);

    glFramebufferTexture2DEXT(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0_EXT,
                              GL_TEXTURE_2D, con->surface->texture, 0);

    uint32_t y1 = con->backing_y_0_top ? con->backing_height : 0;
    uint32_t y2 = con->backing_y_0_top ? 0 : con->backing_height;
    glBlitFramebuffer(0, y1, con->backing_width, y2,
                      0, 0, surface_width(con->surface), surface_height(con->surface),
                      GL_COLOR_BUFFER_BIT, GL_NEAREST);

    bool should_free;
    con->surface->texture = qt5_gl_refresh_internal(con->surface->texture, surface_width(con->surface), surface_height(con->surface), con->gen, &should_free);
    if (should_free) {
        surface_gl_destroy_texture(con->gls, con->surface);
    }
    if (con->surface->texture == 0) {
        surface_gl_create_texture(con->gls, con->surface);
    }
}

static const DisplayChangeListenerOps dcl_gl_ops = {
    .dpy_name             = "qt5-gl",
    .dpy_gfx_update       = qt5_gl_update,
    .dpy_gfx_switch       = qt5_gl_switch,
    .dpy_gfx_check_format = console_gl_check_format,
    .dpy_refresh          = qt5_gl_refresh,
    .dpy_mouse_set        = qt5_mouse_warp,
    .dpy_cursor_define    = qt5_mouse_define,

    .dpy_gl_ctx_create       = qt5_gl_create_context,
    .dpy_gl_ctx_destroy      = qt5_gl_destroy_context,
    .dpy_gl_ctx_make_current = qt5_gl_make_context_current,
    .dpy_gl_ctx_get_current  = qt5_gl_get_current_context,
    .dpy_gl_scanout          = qt5_gl_scanout,
    .dpy_gl_update           = qt5_gl_scanout_flush,
};
#endif

void maru_early_qt5_display_init(enum maru_display_type display_type)
{
#ifdef CONFIG_DARWIN
    ns_run_in_event_loop_with_bool(&qt5_early_prepare, display_type == MARU_DISPLAY_TYPE_OFFSCREEN);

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
    qt5_early_prepare(display_type);
#endif

    switch (display_type) {
    case MARU_DISPLAY_TYPE_ONSCREEN:
        LOG_INFO("Display Type: QT5 Onscreen\n");
        break;
    case MARU_DISPLAY_TYPE_OFFSCREEN:
        LOG_INFO("Display Type: QT5 Offscreen\n");
        break;
#ifdef CONFIG_OPENGL
    case MARU_DISPLAY_TYPE_GL:
        LOG_INFO("Display Type: QT5 GL\n");
        break;
#endif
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

void maru_qt5_display_init(DisplayState *ds, int full_screen)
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
#ifdef CONFIG_OPENGL
    qt5_gl_init_items();
#endif
    for (i = 0; i < qt5_num_outputs; i++) {
        QemuConsole *con = qemu_console_lookup_by_index(i);
#ifdef CONFIG_OPENGL
        qt5_console[i].dcl.ops = display_opengl ? &dcl_gl_ops : &dcl_ops;
        qt5_console[i].gen = 0;
        qt5_console[i].updated = false;
        qt5_console[i].gls = NULL;
        qt5_console[i].ctx = display_opengl ? qt5_gl_create_context_internal(3, 3) : NULL;
        qt5_console[i].is_scanout = false;
        qt5_console[i].scanout_fbs[0] = 0;
#else
        qt5_console[i].dcl.ops = &dcl_ops;
#endif
        qt5_console[i].dcl.con = con;
        register_displaychangelistener(&qt5_console[i].dcl);
        qt5_console[i].idx = i;
    }

    if (full_screen) {
        /* TODO */
    }

    /* TODO
    mouse_mode_notifier.notify = qt2_mouse_mode_change;
    qemu_add_mouse_mode_change_notifier(&mouse_mode_notifier);
    */

    /* TODO: cursor control */
}
