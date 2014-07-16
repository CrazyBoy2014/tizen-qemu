#pragma GCC diagnostic ignored "-Wunused-variable"

#include "ui/console.h"
#include "qt5_internal.h"

static Notifier mouse_mode_notifier;
static int qt5_num_outputs;

static struct qt5_state {
    DisplayChangeListener dcl;
    DisplaySurface *surface;

    int idx;
} *qt5_console;

static void qt5_update(DisplayChangeListener *dcl,
                       int x, int y, int w, int h)
{
    struct qt5_state *state = container_of(dcl, struct qt5_state, dcl);
    DisplaySurface *surf = qemu_console_surface(dcl->con);

    if (!surf) {
        return;
    }

    qt5_update_internal(surface_data(surf), surface_width(surf), surface_height(surf));
}

static void qt5_switch(DisplayChangeListener *dcl,
                       DisplaySurface *new_surface)
{
//    fprintf(stdout, "##### qt5_switch\n");
}

static void qt5_refresh(DisplayChangeListener *dcl)
{
    struct qt5_state *con = container_of(dcl, struct qt5_state, dcl);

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

void qt5_display_init(DisplayState *ds, int full_screen)
{
    int flags;
    uint8_t data = 0;
    char *filename;
    int i;

    // prepare gui
    qt5_prepare();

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

    // TODO: show icon

    if (full_screen) {
        // TODO
    }

    /* TODO
    mouse_mode_notifier.notify = qt2_mouse_mode_change;
    qemu_add_mouse_mode_change_notifier(&mouse_mode_notifier);
    */

    // TODO: cursor control
}
