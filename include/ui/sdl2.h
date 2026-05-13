#ifndef SDL2_H
#define SDL2_H

/* Avoid compiler warning because macro is redefined in SDL_syswm.h. */
#undef WIN32_LEAN_AND_MEAN

#include <SDL.h>

/* with Alpine / muslc SDL headers pull in directfb headers
 * which in turn trigger warning about redundant decls for
 * direct_waitqueue_deinit.
 */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wredundant-decls"

#include <SDL_syswm.h>

#pragma GCC diagnostic pop

#ifdef CONFIG_SDL_IMAGE
# include <SDL_image.h>
#endif

#ifdef CONFIG_SDL_TTF
# include <SDL_ttf.h>
#endif

#include "ui/kbd-state.h"
#include "qemu/timer.h"
#ifdef CONFIG_OPENGL
# include "ui/egl-helpers.h"
#endif

#ifdef CONFIG_TIZEN_UI
#include "tizen/src/util/ui_operations.h"
#include "tizen/src/emul_state.h"
#endif

struct sdl2_console {
    DisplayGLCtx dgc;
    DisplayChangeListener dcl;
    DisplaySurface *surface;
    DisplayOptions *opts;
    SDL_Texture *texture;
    SDL_Window *real_window;
    SDL_Renderer *real_renderer;
    int idx;
    int last_vm_running; /* per console for caption reasons */
    int x, y, w, h;
    int hidden;
    int opengl;
    int updates;
    int idle_counter;
    int ignore_hotkeys;
    bool gui_keysym;
    SDL_GLContext winctx;
    QKbdState *kbd;
#ifdef CONFIG_OPENGL
    QemuGLShader *gls;
    egl_fb guest_fb;
    egl_fb win_fb;
    bool y0_top;
    bool scanout_mode;
    
    // Tizen UI sidebar window (OpenGL path only)
    SDL_Window *ui_window;
    SDL_Renderer *ui_renderer;
    bool ui_window_initialized;
#endif
    
    // Context menu fields
    bool context_menu_visible;
    int context_menu_x;
    int context_menu_y;
    int context_menu_width;
    int context_menu_height;
    int context_menu_item_count;
    int context_menu_hovered_item;
    float context_menu_item_elevation[9];  /* Animation elevation 0.0-1.0 for each menu item */
    QEMUTimer *context_menu_anim_timer;    /* Timer for hover animation */
    int64_t context_menu_anim_last_time;  /* Last animation tick timestamp (for delta-time) */
    
    // Context menu popup window (separate from main window to avoid OpenGL conflict)
    SDL_Window *context_menu_window;
    SDL_Renderer *context_menu_renderer;
    bool context_menu_initialized;
    bool context_menu_close_pending;
    int64_t context_menu_close_check_time;
    int64_t context_menu_open_time;  // Time when menu was opened (for grace period)
    
    // Submenu fields for Rotate option
    bool rotate_submenu_visible;
    int rotate_submenu_x;
    int rotate_submenu_y;
    int rotate_submenu_width;
    int rotate_submenu_height;
    int rotate_submenu_item_count;
    int rotate_submenu_hovered_item;
    SDL_Window *rotate_submenu_window;
    SDL_Renderer *rotate_submenu_renderer;
    bool rotate_submenu_initialized;
    
    // Submenu fields for Scale option
    bool scale_submenu_visible;
    int scale_submenu_x;
    int scale_submenu_y;
    int scale_submenu_width;
    int scale_submenu_height;
    int scale_submenu_item_count;
    int scale_submenu_hovered_item;
    SDL_Window *scale_submenu_window;
    SDL_Renderer *scale_submenu_renderer;
    bool scale_submenu_initialized;
    
    // Submenu fields for Advanced option
    bool advanced_submenu_visible;
    int advanced_submenu_x;
    int advanced_submenu_y;
    int advanced_submenu_width;
    int advanced_submenu_height;
    int advanced_submenu_item_count;
    int advanced_submenu_hovered_item;
    SDL_Window *advanced_submenu_window;
    SDL_Renderer *advanced_submenu_renderer;
    bool advanced_submenu_initialized;
    
    // Sub-submenu fields for Controller Options (inside Advanced submenu)
    bool controller_submenu_visible;
    int controller_submenu_x;
    int controller_submenu_y;
    int controller_submenu_width;
    int controller_submenu_height;
    int controller_submenu_item_count;
    int controller_submenu_hovered_item;
    SDL_Window *controller_submenu_window;
    SDL_Renderer *controller_submenu_renderer;
    bool controller_submenu_initialized;
    
    // Force Close / Force Reboot confirmation dialog fields
    bool force_close_dialog_visible;
    SDL_Window *force_close_dialog_window;
    SDL_Renderer *force_close_dialog_renderer;
    bool force_close_dialog_initialized;
    int force_close_dialog_hovered_button;  // 0 = No, 1 = Yes, -1 = none
    int force_close_dialog_type;  // 0 = Force Close, 1 = Force Reboot
    QEMUTimer *force_reboot_timer;  // 1-second delay timer for hardware reset
    
#ifdef CONFIG_SDL_TTF
    // TTF font support
    TTF_Font *menu_font;
#endif
    
    // Detailed Info window fields
    bool detailed_info_visible;
    SDL_Window *detailed_info_window;
    SDL_Renderer *detailed_info_renderer;
    bool detailed_info_initialized;
    int scroll_offset;
    int max_scroll_offset;
    
    // About window fields
    bool about_window_visible;
    SDL_Window *about_window;
    SDL_Renderer *about_window_renderer;
    bool about_window_initialized;
    bool about_window_close_hovered;
    bool about_window_link_hovered;
    
    // Screenshot dialog fields
    bool screenshot_visible;
    SDL_Window *screenshot_window;
    SDL_Renderer *screenshot_renderer;
    bool screenshot_initialized;
    int screenshot_hovered_btn;
    int screenshot_zoom_level;
    SDL_Surface *screenshot_surface;
    SDL_Texture *screenshot_texture;
    int screenshot_scroll_x;
    int screenshot_scroll_y;
    
    // Window state flags
    bool always_on_top;
    bool move_mode_active;
    bool move_waiting_for_click;  // True after selecting Move, waiting for first click
    int move_start_x;
    int move_start_y;
    int move_window_start_x;
    int move_window_start_y;
    
    // Sidebar visibility state (for Controller Options submenu marker)
    bool sidebar_visible;
    
    // Docking state
    int dock_position;          // TizenDockPosition enum value
    bool sidebar_dragging;      // True when user is dragging the sidebar
    int drag_start_x;           // Mouse start position when drag began
    int drag_start_y;           
    int drag_window_start_x;    // Window position when drag began
    int drag_window_start_y;    
    bool drag_out_triggered;    // True when docked sidebar dragged far enough to detach
    int recently_float_x;       // Last floating position (screen coords)
    int recently_float_y;       
    SDL_Window *rubber_band_window;    // Rubber band preview window
    SDL_Renderer *rubber_band_renderer;
    
    // Scale factor for window scaling (1.0 = 100%, 0.75 = 75%, etc.)
    float scale_factor;
    int original_surface_width;
    int original_surface_height;
    
    // VM configuration fields for detailed info
    char *vm_name;
    char *skin_name;
    char *cpu_arch;
    int ram_size;
    char *display_resolution;
    int display_density;
    char *network_type;
    bool cpu_virtualization;
    bool gpu_virtualization;
    char *platform_image_version;
    char *platform_image_file;
    char *kernel_log_file;
    char *emulator_log_file;
    char *platform_version;
    int process_num;
    char *kernel_path;
};

#ifdef CONFIG_SDL_TTF
// TTF functions
int sdl2_ttf_init(struct sdl2_console *scon);
void sdl2_ttf_cleanup(struct sdl2_console *scon);
#endif

void sdl2_window_create(struct sdl2_console *scon);
void sdl2_window_destroy(struct sdl2_console *scon);
void sdl2_window_resize(struct sdl2_console *scon);
void sdl2_poll_events(struct sdl2_console *scon);

void sdl2_process_key(struct sdl2_console *scon,
                      SDL_KeyboardEvent *ev);
void sdl2_release_modifiers(struct sdl2_console *scon);

void sdl2_2d_update(DisplayChangeListener *dcl,
                    int x, int y, int w, int h);
void sdl2_2d_switch(DisplayChangeListener *dcl,
                    DisplaySurface *new_surface);
void sdl2_2d_refresh(DisplayChangeListener *dcl);
void sdl2_2d_redraw(struct sdl2_console *scon);
void sdl2_2d_window_resized(struct sdl2_console *scon);
bool sdl2_2d_check_format(DisplayChangeListener *dcl,
                          pixman_format_code_t format);

void sdl2_gl_update(DisplayChangeListener *dcl,
                    int x, int y, int w, int h);
void sdl2_gl_switch(DisplayChangeListener *dcl,
                    DisplaySurface *new_surface);
void sdl2_gl_refresh(DisplayChangeListener *dcl);
void sdl2_gl_redraw(struct sdl2_console *scon);

QEMUGLContext sdl2_gl_create_context(DisplayGLCtx *dgc,
                                     QEMUGLParams *params);
void sdl2_gl_destroy_context(DisplayGLCtx *dgc, QEMUGLContext ctx);
int sdl2_gl_make_context_current(DisplayGLCtx *dgc,
                                 QEMUGLContext ctx);

void sdl2_gl_scanout_disable(DisplayChangeListener *dcl);
void sdl2_gl_scanout_texture(DisplayChangeListener *dcl,
                             uint32_t backing_id,
                             bool backing_y_0_top,
                             uint32_t backing_width,
                             uint32_t backing_height,
                             uint32_t x, uint32_t y,
                             uint32_t w, uint32_t h,
                             void *d3d_tex2d);
void sdl2_gl_scanout_flush(DisplayChangeListener *dcl,
                           uint32_t x, uint32_t y, uint32_t w, uint32_t h);

#define TOOLBAR_WIDTH 50
#define BUTTON_SIZE 40
#define BUTTON_SPACING 5

/* Dock position for sidebar controller */
typedef enum {
    TIZEN_DOCK_NONE = -1,       /* Floating (not docked) */
    TIZEN_DOCK_RIGHT_TOP = 0,
    TIZEN_DOCK_RIGHT_CENTER = 1,
    TIZEN_DOCK_RIGHT_BOTTOM = 2,
} TizenDockPosition;

#define TIZEN_DOCK_ZONE_DEPTH 30   /* Pixels from right edge for dockable detection */
#define TIZEN_DRAG_THRESHOLD 20     /* Min pixels to drag before detaching */

void tizen_create_ui_window(struct sdl2_console *scon);
void tizen_update_ui_window_position(struct sdl2_console *scon);
void tizen_draw_ui_sidebar(struct sdl2_console *scon);
void tizen_cleanup_ui_window(void);
void tizen_handle_button_event(struct sdl2_console *scon, int x, int y, bool pressed);
void tizen_handle_mouse_motion(int x, int y);
void tizen_check_long_press(void);

/* Docking functions */
void tizen_dock_sidebar(struct sdl2_console *scon, TizenDockPosition position);
void tizen_undock_sidebar(struct sdl2_console *scon, int float_x, int float_y);
void tizen_handle_sidebar_drag_start(struct sdl2_console *scon, int mouse_x, int mouse_y);
void tizen_handle_sidebar_drag_motion(struct sdl2_console *scon, int mouse_x, int mouse_y);
void tizen_handle_sidebar_drag_end(struct sdl2_console *scon);
void tizen_show_rubber_band(struct sdl2_console *scon, int x, int y, int w, int h);
void tizen_hide_rubber_band(struct sdl2_console *scon);
TizenDockPosition tizen_detect_dock_zone(struct sdl2_console *scon, int sidebar_left_x, int sidebar_y, int sidebar_h);
void tizen_set_sidebar_visible(struct sdl2_console *scon, bool visible);
bool tizen_is_point_on_button(int x, int y);

// Context menu functions
void sdl2_create_context_menu(struct sdl2_console *scon, int x, int y);
void sdl2_show_context_menu(struct sdl2_console *scon, int x, int y);
void sdl2_hide_context_menu(struct sdl2_console *scon);
void sdl2_handle_context_menu_event(struct sdl2_console *scon, SDL_Event *ev);
void sdl2_handle_popup_window_event(struct sdl2_console *scon, SDL_Event *ev);
void sdl2_draw_context_menu(struct sdl2_console *scon);
void sdl2_destroy_context_menu(struct sdl2_console *scon);
bool sdl2_is_point_in_context_menu(struct sdl2_console *scon, int x, int y);
int sdl2_get_context_menu_item_at(struct sdl2_console *scon, int x, int y);

// Context menu window functions
void sdl2_create_context_menu_window(struct sdl2_console *scon);
void sdl2_update_context_menu_window_position(struct sdl2_console *scon);
void sdl2_destroy_context_menu_window(struct sdl2_console *scon);

// Rotate submenu functions
bool sdl2_is_point_in_rotate_submenu(struct sdl2_console *scon, int x, int y);
int sdl2_get_rotate_submenu_item_at(struct sdl2_console *scon, int x, int y);
void sdl2_show_rotate_submenu(struct sdl2_console *scon);
void sdl2_hide_rotate_submenu(struct sdl2_console *scon);
void sdl2_draw_rotate_submenu(struct sdl2_console *scon);

// Scale submenu functions
bool sdl2_is_point_in_scale_submenu(struct sdl2_console *scon, int x, int y);
int sdl2_get_scale_submenu_item_at(struct sdl2_console *scon, int x, int y);
void sdl2_show_scale_submenu(struct sdl2_console *scon);
void sdl2_hide_scale_submenu(struct sdl2_console *scon);
void sdl2_draw_scale_submenu(struct sdl2_console *scon);

// Scale window function
void tizen_scale_window(struct sdl2_console *scon, float scale_factor);

// Force Close confirmation dialog functions
void tizen_show_force_close_dialog(struct sdl2_console *scon);
void tizen_hide_force_close_dialog(struct sdl2_console *scon);
void tizen_draw_force_close_dialog(struct sdl2_console *scon);
void tizen_destroy_force_close_dialog(struct sdl2_console *scon);

// Detailed Info window functions
void tizen_parse_vm_config(struct sdl2_console *scon, const char *config_path);
void tizen_free_vm_config(struct sdl2_console *scon);
void tizen_show_detailed_info(struct sdl2_console *scon);
void tizen_hide_detailed_info(struct sdl2_console *scon);
void tizen_draw_detailed_info(struct sdl2_console *scon);
void tizen_detailed_info_scroll(struct sdl2_console *scon, int direction);

// About window functions
void tizen_show_about_window(struct sdl2_console *scon);
void tizen_hide_about_window(struct sdl2_console *scon);
void tizen_draw_about_window(struct sdl2_console *scon);
void tizen_destroy_about_window(struct sdl2_console *scon);
#endif /* SDL2_H */
