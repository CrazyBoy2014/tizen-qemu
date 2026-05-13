/*
 * Tizen QEMU Context Menu Implementation
 * 
 * Right-click context menu for Tizen emulator
 */

#include "qemu/osdep.h"
#include "qemu/module.h"
#include "ui/sdl2.h"
#include "context_menu.h"
#include "ui_common.h"
#include "sysemu/runstate.h"
#include "sysemu/runstate-action.h"
#include "sysemu/sysemu.h"
#include "qemu/timer.h"
#include "tizen/src/ecs/ecs.h"
#include "about_window.h"
#include "screenshot.h"
#include "tizen/src/ui/shell_launch.h"
#include "tizen/src/ui/ecp_launch.h"
#include "tizen/src/hw/virtio/maru_virtio_input.h"
#include "tizen/src/ui/controller.h"
#include "tizen/src/emul_state.h"

#ifdef CONFIG_SDL_TTF
#include <SDL2/SDL_ttf.h>
#endif

#include "util/new_debug_ch.h"

DECLARE_DEBUG_CHANNEL(ui);

/* =============================================================================
 * Menu Data Tables
 * ============================================================================= */

/* Context menu items: label, icon, has_submenu, has_checkmark, submenu_index, shortcut */
static const MenuItem main_menu_items[CONTEXT_MENU_ITEM_COUNT] = {
    {"Detailed Info",  NULL,                false, false, -1, "Ctrl+Shift+F1"},
    {"Always on Top",  NULL,                false, true,  -1, "Ctrl+Shift+T"},
    {"Move",           "move.png",          false, false, -1, "Ctrl+Shift+M"},
    {"Rotate",         "rotate.png",        true,  false,  0, NULL},  /* Submenu - no direct shortcut */
    {"Scale",          "scale.png",         true,  false,  1, NULL},  /* Submenu - no direct shortcut */
    {"Advanced",       "advanced.png",      true,  false,  2, NULL},  /* Submenu - no direct shortcut */
    {"Shell",          "shell.png",         false, false, -1, "Ctrl+Shift+S"},
    {"Control Panel",  "control_panel.png", false, false, -1, "Ctrl+Shift+P"},
    {"Close",          "close.png",         false, false, -1, "Ctrl+Shift+F4"},
};

/* Submenu label arrays - defined with pointers for external access */
static const char *_rotate_submenu_labels[ROTATE_SUBMENU_ITEM_COUNT] = {
    "Portrait", "Landscape", "Reverse Portrait", "Reverse Landscape"
};

static const char *_scale_submenu_labels[SCALE_SUBMENU_ITEM_COUNT] = {
    "1x", "3/4x", "1/2x", "1/4x"
};

static const char *_advanced_submenu_labels[ADVANCED_SUBMENU_ITEM_COUNT] = {
    "Controller Options", "Screenshot", "About", "Force Reboot", "Force Close"
};

static const char *advanced_submenu_icons[ADVANCED_SUBMENU_ITEM_COUNT] = {
    NULL, "screen_shot.png", "about.png", NULL, NULL
};

static const char *advanced_submenu_shortcuts[ADVANCED_SUBMENU_ITEM_COUNT] = {
    NULL, "Ctrl+Shift+F12", NULL, "Ctrl+Shift+Del", NULL
};

// Dynamic controller submenu labels - allocated at runtime
// Controllers are listed first, then separator, then None, Docked, Floating
static const char *_controller_submenu_labels[CONTROLLER_SUBMENU_MAX_ITEMS];
static int controller_submenu_item_count = 0;

// Index where "None, Docked, Floating" starts (after controller list + separator)
static int controller_options_start_index = 0;

// Cached controller list (reference to controller.c's cache)
static char **cached_controller_list = NULL;
static int cached_controller_count = 0;

/**
 * Build dynamic controller submenu labels.
 * Structure: [controller names...] [separator] [None] [Docked] [Floating]
 * 
 * Uses cached controller list from controller.c (loaded once at startup).
 */
static void build_controller_submenu_labels(struct sdl2_console *scon)
{
    const char *skin_path = get_emul_skin_path();
    
    // Get available controllers (cached in controller.c)
    if (skin_path) {
        cached_controller_list = tizen_get_available_controllers(skin_path, &cached_controller_count);
    }
    
    // Build label array: [controllers...] [separator] [None] [Docked] [Floating]
    int idx = 0;
    
    // Add controller names
    for (int i = 0; i < cached_controller_count && idx < CONTROLLER_SUBMENU_MAX_ITEMS - 3; i++) {
        _controller_submenu_labels[idx++] = cached_controller_list[i];
    }
    
    // Store the index where separator should be drawn (after last controller)
    controller_options_start_index = idx;
    
    // Add fixed options (no NULL separator item - separator is drawn between items)
    _controller_submenu_labels[idx++] = "None";
    _controller_submenu_labels[idx++] = "Docked";
    _controller_submenu_labels[idx++] = "Floating";
    
    controller_submenu_item_count = idx;
}

/* Expose labels for sdl2.c */
const char *context_menu_labels[CONTEXT_MENU_ITEM_COUNT] = {
    "Detailed Info", "Always on Top", "Move", "Rotate", 
    "Scale", "Advanced", "Shell", "Control Panel", "Close"
};
const char *context_menu_icons[CONTEXT_MENU_ITEM_COUNT];

/* Pointer exports for external access */
const char **rotate_submenu_labels_ptr = _rotate_submenu_labels;
const char **scale_submenu_labels_ptr = _scale_submenu_labels;
const char **advanced_submenu_labels_ptr = _advanced_submenu_labels;
const char **controller_submenu_labels_ptr = _controller_submenu_labels;

/* Local macros for internal use */
#undef rotate_submenu_labels
#undef scale_submenu_labels
#undef advanced_submenu_labels
#undef controller_submenu_labels
#define rotate_submenu_labels     _rotate_submenu_labels
#define scale_submenu_labels      _scale_submenu_labels
#define advanced_submenu_labels   _advanced_submenu_labels
#define controller_submenu_labels _controller_submenu_labels

/* =============================================================================
 * Force Reboot Timer Callback
 * ============================================================================= */

/* Timer callback: performs hardware-level VM reset after the 1-second delay */
void force_reboot_timer_cb(void *opaque)
{
    (void)opaque;  /* unused — qemu_system_reset_request doesn't need scon */
    LOG_INFO("[Force Reboot] Hardware reset timer fired — requesting VM reset\n");
    qemu_system_reset_request(SHUTDOWN_CAUSE_GUEST_RESET);
}

/* =============================================================================
 * Animation Timer
 * ============================================================================= */

/* Animation duration in real time — animation completes in this time regardless of timer interval */
#define ELEVATION_DURATION_MS 130  /* 130ms for full elevation transition */
#define ANIM_TIMER_INTERVAL_MS 16  /* ~60fps timer interval (smooth enough for most displays) */

static void context_menu_anim_timer_cb(void *opaque)
{
    struct sdl2_console *scon = (struct sdl2_console *)opaque;
    if (!scon->context_menu_visible) {
        return;
    }
    
    /* Calculate delta-time for frame-rate-independent animation */
    int64_t now = qemu_clock_get_ms(QEMU_CLOCK_REALTIME);
    float dt = (scon->context_menu_anim_last_time == 0) ? ANIM_TIMER_INTERVAL_MS 
               : (float)(now - scon->context_menu_anim_last_time);
    scon->context_menu_anim_last_time = now;
    
    /* Step = fraction of total animation per ms * elapsed ms */
    float step = (dt / ELEVATION_DURATION_MS);
    
    bool needs_redraw = false;
    
    for (int i = 0; i < CONTEXT_MENU_ITEM_COUNT; i++) {
        float target = (i == scon->context_menu_hovered_item) ? 1.0f : 0.0f;
        float current = scon->context_menu_item_elevation[i];
        
        if (current < target) {
            current += step;
            if (current > target) current = target;
            scon->context_menu_item_elevation[i] = current;
            needs_redraw = true;
        } else if (current > target) {
            current -= step;
            if (current < target) current = target;
            scon->context_menu_item_elevation[i] = current;
            needs_redraw = true;
        }
    }
    
    if (needs_redraw) {
        tizen_draw_context_menu(scon);
    }
    
    /* Re-arm timer if any item is still animating */
    bool any_animating = false;
    for (int i = 0; i < CONTEXT_MENU_ITEM_COUNT; i++) {
        float target = (i == scon->context_menu_hovered_item) ? 1.0f : 0.0f;
        if (scon->context_menu_item_elevation[i] != target) {
            any_animating = true;
            break;
        }
    }
    
    if (any_animating) {
        timer_mod(scon->context_menu_anim_timer,
                  qemu_clock_get_ms(QEMU_CLOCK_REALTIME) + ANIM_TIMER_INTERVAL_MS);
    }
}

static void start_menu_animation(struct sdl2_console *scon)
{
    if (!scon->context_menu_anim_timer) {
        scon->context_menu_anim_timer = timer_new_ms(QEMU_CLOCK_REALTIME,
            context_menu_anim_timer_cb, scon);
    }
    timer_mod(scon->context_menu_anim_timer,
              qemu_clock_get_ms(QEMU_CLOCK_REALTIME) + ANIM_TIMER_INTERVAL_MS);
}

/* =============================================================================
 * Initialization & Cleanup
 * ============================================================================= */

void tizen_context_menu_init(void)
{
    /* Initialize icon pointers */
    for (int i = 0; i < CONTEXT_MENU_ITEM_COUNT; i++) {
        context_menu_icons[i] = main_menu_items[i].icon;
    }
}

void tizen_context_menu_cleanup(void)
{
    /* Timer is freed automatically with scon — nothing extra to clean up */
}

/* =============================================================================
 * Submenu Management
 * ============================================================================= */

static void tizen_hide_all_submenus(struct sdl2_console *scon)
{
    struct {
        SDL_Window **window;
        bool *visible;
        int *hovered;
    } submenus[] = {
        {&scon->rotate_submenu_window, &scon->rotate_submenu_visible, &scon->rotate_submenu_hovered_item},
        {&scon->scale_submenu_window, &scon->scale_submenu_visible, &scon->scale_submenu_hovered_item},
        {&scon->advanced_submenu_window, &scon->advanced_submenu_visible, &scon->advanced_submenu_hovered_item},
        {&scon->controller_submenu_window, &scon->controller_submenu_visible, &scon->controller_submenu_hovered_item},
    };
    
    for (int i = 0; i < 4; i++) {
        if (*submenus[i].window) {
            SDL_HideWindow(*submenus[i].window);
        }
        *submenus[i].visible = false;
        *submenus[i].hovered = -1;
    }
}

/* =============================================================================
 * Drawing Functions
 * ============================================================================= */

/* Submenu type identifiers for separator control */
#define SUBMENU_TYPE_ROTATE     0
#define SUBMENU_TYPE_SCALE      1
#define SUBMENU_TYPE_ADVANCED   2
#define SUBMENU_TYPE_CONTROLLER 3
#define SUBMENU_TYPE_NONE       -1

static void draw_submenu_generic(SDL_Renderer *renderer, int width, int height,
                                 int item_count, int item_height,
                                 const char **labels, const char **icons,
                                 const char **shortcuts,
                                 int hovered_item, TTF_Font *font, int submenu_type,
                                 int selected_item,
                                 const bool *selected_items)  // Array for multiple selections (NULL for single selection)
{
    const UIColorScheme *colors = &ui_default_colors;
    
    /* Clear background */
    SDL_SetRenderDrawColor(renderer, colors->bg_color.r, colors->bg_color.g, 
                           colors->bg_color.b, colors->bg_color.a);
    SDL_RenderClear(renderer);
    
    SDL_Rect menu_rect = {0, 0, width, height};
    SDL_RenderFillRect(renderer, &menu_rect);
    ui_draw_decorated_border(renderer, &menu_rect, colors->border_color, 1);
    
    /* Draw items */
    for (int i = 0; i < item_count; i++) {
        int y_offset = i * item_height;
        bool is_hovered = (i == hovered_item);
        const char *icon = icons ? icons[i] : NULL;
        const char *shortcut = shortcuts ? shortcuts[i] : NULL;
        
        /* Draw hover highlight with lift effect */
        if (is_hovered) {
            /* Draw drop shadow beneath the item (simulates elevation) */
            SDL_Color shadow_color = {0, 0, 0, 30};
            for (int s = 0; s < 4; s++) {
                SDL_SetRenderDrawColor(renderer, shadow_color.r, shadow_color.g, 
                                       shadow_color.b, shadow_color.a - s * 6);
                SDL_Rect shadow_rect = {3 + s, y_offset + item_height - 4 + s, 
                                        width - 6 - s, 1};
                SDL_RenderFillRect(renderer, &shadow_rect);
            }
            /* Draw right shadow edge */
            for (int s = 0; s < 3; s++) {
                SDL_SetRenderDrawColor(renderer, shadow_color.r, shadow_color.g, 
                                       shadow_color.b, shadow_color.a - s * 8);
                SDL_Rect shadow_rect = {width - 3 + s, y_offset + 3, 1, item_height - 3};
                SDL_RenderFillRect(renderer, &shadow_rect);
            }
            
            /* Draw the hovered item background (shifted up 1px for lift effect) */
            SDL_Rect item_rect = {2, y_offset - 1, width - 4, item_height};
            SDL_SetRenderDrawColor(renderer, colors->hover_bg.r, colors->hover_bg.g, 
                                   colors->hover_bg.b, colors->hover_bg.a);
            SDL_RenderFillRect(renderer, &item_rect);
            SDL_SetRenderDrawColor(renderer, colors->hover_border.r, colors->hover_border.g,
                                   colors->hover_border.b, colors->hover_border.a);
            SDL_RenderDrawRect(renderer, &item_rect);
        }
        
        /* Check if this is a separator item (NULL label) */
        bool is_separator = (labels[i] == NULL);
        
        if (is_separator) {
            /* Draw separator line in the middle of the item's area */
            int separator_y = y_offset + item_height / 2;
            ui_draw_etched_separator(renderer, 5, separator_y, width - 6);
            continue;  /* Skip the rest of the rendering for separator items */
        }
        
        /* Draw separator based on submenu type:
         * - Rotate submenu: NO separators between items
         * - Scale submenu: NO separators between items
         * - Advanced submenu: After "Screenshot" (index 1)
         * - Controller submenu: Before "None" (at controller_options_start_index)
         */
        bool draw_separator_before = false;
        if (submenu_type == SUBMENU_TYPE_ADVANCED && i == 2) {
            /* Advanced: separator before About (index 2, after Screenshot) */
            draw_separator_before = true;
        } else if (submenu_type == SUBMENU_TYPE_CONTROLLER && i == controller_options_start_index) {
            /* Controller: separator before "None" (at controller_options_start_index) */
            draw_separator_before = true;
        }
        
        if (draw_separator_before) {
            ui_draw_etched_separator(renderer, 5, y_offset, width - 6);
        }
        
        /* Draw icon */
        if (icon) {
            ui_draw_icon(renderer, icon, 8, y_offset + (item_height - SUBMENU_ICON_SIZE) / 2, SUBMENU_ICON_SIZE);
        }
        
        /* Draw radio-button style marker for selected item(s) */
        bool is_selected = false;
        if (selected_items) {
            /* Multiple selection mode - use array */
            is_selected = selected_items[i];
        } else if (selected_item >= 0) {
            /* Single selection mode - use index */
            is_selected = (i == selected_item);
        }
        
        if (is_selected) {
            int dot_x = width - 15;
            int dot_y = y_offset + item_height / 2;
            int dot_r = 4;
            SDL_SetRenderDrawColor(renderer, colors->text_color.r, colors->text_color.g,
                                   colors->text_color.b, colors->text_color.a);
            for (int dy = -dot_r; dy <= dot_r; dy++) {
                for (int dx = -dot_r; dx <= dot_r; dx++) {
                    if (dx*dx + dy*dy <= dot_r*dot_r) {
                        SDL_RenderDrawPoint(renderer, dot_x + dx, dot_y + dy);
                    }
                }
            }
        }
        
        /* Draw text */
        int text_x = icon ? 30 : 12;
        int text_y = y_offset + 5;
        
#ifdef CONFIG_SDL_TTF
        if (font) {
            ui_render_text_with_shadow(renderer, font, labels[i], text_x, text_y,
                                       colors->text_color, colors->text_shadow);
        } else
#endif
        {
            ui_draw_bitmap_text(renderer, labels[i], text_x + 1, text_y + 1, colors->text_shadow);
            ui_draw_bitmap_text(renderer, labels[i], text_x, text_y, colors->text_color);
        }
        
        /* Draw shortcut hint if present */
        if (shortcut) {
            SDL_Color shortcut_color = {120, 120, 120, 255};
#ifdef CONFIG_SDL_TTF
            if (font) {
                int text_w = 0, text_h = 0;
                TTF_SizeText(font, shortcut, &text_w, &text_h);
                int shortcut_x = width - text_w - 10;
                SDL_Color shortcut_shadow = {200, 200, 200, 255};
                ui_render_text_with_shadow(renderer, font, shortcut, 
                                           shortcut_x, text_y, shortcut_color, shortcut_shadow);
            } else
#endif
            {
                int shortcut_x = width - 60;
                ui_draw_bitmap_text(renderer, shortcut, shortcut_x, text_y, shortcut_color);
            }
        }
    }
    
    SDL_RenderPresent(renderer);
}

void tizen_draw_context_menu(struct sdl2_console *scon)
{
    if (!scon->context_menu_visible || !scon->context_menu_renderer) return;
    
    /* Start animation timer to smoothly transition elevation values */
    start_menu_animation(scon);
    
    SDL_Renderer *renderer = scon->context_menu_renderer;
    const UIColorScheme *colors = &ui_default_colors;
    
    /* Clear and draw background */
    SDL_SetRenderDrawColor(renderer, colors->bg_color.r, colors->bg_color.g, 
                           colors->bg_color.b, colors->bg_color.a);
    SDL_RenderClear(renderer);
    
    SDL_Rect menu_rect = {0, 0, scon->context_menu_width, scon->context_menu_height};
    SDL_RenderFillRect(renderer, &menu_rect);
    ui_draw_decorated_border(renderer, &menu_rect, colors->border_color, 1);
    
    /* Draw menu items */
    for (int i = 0; i < scon->context_menu_item_count; i++) {
        const MenuItem *item = &main_menu_items[i];
        int y_offset = i * CONTEXT_MENU_ITEM_HEIGHT;
        bool is_checked = (i == 1) && scon->always_on_top;
        
        /* Draw hover highlight with animated lift effect */
        float elevation = scon->context_menu_item_elevation[i];
        if (elevation > 0.01f) {
            /* Interpolate lift offset: 0 at rest, -1 at full elevation */
            int lift_y = (int)(elevation * 1.0f);
            
            /* Draw drop shadow beneath the item (intensity scales with elevation) */
            int shadow_layers = (int)(elevation * 4.0f);
            if (shadow_layers < 1) shadow_layers = 1;
            SDL_Color shadow_color = {0, 0, 0, (Uint8)(30 * elevation)};
            for (int s = 0; s < shadow_layers; s++) {
                SDL_SetRenderDrawColor(renderer, shadow_color.r, shadow_color.g, 
                                       shadow_color.b, shadow_color.a - (int)(s * 6 * elevation));
                SDL_Rect shadow_rect = {3 + s, y_offset + CONTEXT_MENU_ITEM_HEIGHT - 2 + s, 
                                        scon->context_menu_width - 6 - s, 1};
                SDL_RenderFillRect(renderer, &shadow_rect);
            }
            /* Draw right shadow edge */
            int right_layers = (int)(elevation * 3.0f);
            if (right_layers < 1) right_layers = 1;
            for (int s = 0; s < right_layers; s++) {
                SDL_SetRenderDrawColor(renderer, shadow_color.r, shadow_color.g, 
                                       shadow_color.b, shadow_color.a - (int)(s * 8 * elevation));
                SDL_Rect shadow_rect = {scon->context_menu_width - 3 + s, y_offset + 3, 1, CONTEXT_MENU_ITEM_HEIGHT - 3};
                SDL_RenderFillRect(renderer, &shadow_rect);
            }
            
            /* Draw the hovered item background (shifted up by lift amount) */
            SDL_Rect item_rect = {2, y_offset - lift_y, scon->context_menu_width - 4, CONTEXT_MENU_ITEM_HEIGHT};
            /* Interpolate background color between normal and hover */
            Uint8 bg_r = colors->bg_color.r + (Uint8)((colors->hover_bg.r - colors->bg_color.r) * elevation);
            Uint8 bg_g = colors->bg_color.g + (Uint8)((colors->hover_bg.g - colors->bg_color.g) * elevation);
            Uint8 bg_b = colors->bg_color.b + (Uint8)((colors->hover_bg.b - colors->bg_color.b) * elevation);
            SDL_SetRenderDrawColor(renderer, bg_r, bg_g, bg_b, 255);
            SDL_RenderFillRect(renderer, &item_rect);
            /* Border fades in with elevation */
            Uint8 brd_a = (Uint8)(255 * elevation);
            SDL_SetRenderDrawColor(renderer, colors->hover_border.r, colors->hover_border.g,
                                   colors->hover_border.b, brd_a);
            SDL_RenderDrawRect(renderer, &item_rect);
        }
        
        /* Draw separator only after specific items:
         * - After item 0 (Detailed Info) - 1st item
         * - After item 4 (Scale) - 5th item
         * - After item 7 (Control Panel) - 8th item
         */
        if (i == 0 || i == 4 || i == 7) {
            ui_draw_etched_separator(renderer, 5, (i + 1) * CONTEXT_MENU_ITEM_HEIGHT - 1, 
                                     scon->context_menu_width - 6);
        }
        
        /* Draw icon */
        if (item->icon) {
            int icon_y = y_offset + (CONTEXT_MENU_ITEM_HEIGHT - MENU_ICON_SIZE) / 2;
            ui_draw_icon(renderer, item->icon, 8, icon_y, MENU_ICON_SIZE);
        }
        
        /* Draw text */
        int text_x = item->icon ? 32 : 12;
        int text_y = y_offset + 6;
        
#ifdef CONFIG_SDL_TTF
        if (scon->menu_font) {
            ui_render_text_with_shadow(renderer, scon->menu_font, item->label, 
                                       text_x, text_y, colors->text_color, colors->text_shadow);
        } else
#endif
        {
            ui_draw_bitmap_text(renderer, item->label, text_x + 1, text_y + 1, colors->text_shadow);
            ui_draw_bitmap_text(renderer, item->label, text_x, text_y, colors->text_color);
        }
        
        /* Draw shortcut hint (if any) - right aligned before checkmark/arrow */
        if (item->shortcut) {
            /* Draw shortcut text in gray, right-aligned */
            SDL_Color shortcut_color = {120, 120, 120, 255};
#ifdef CONFIG_SDL_TTF
            if (scon->menu_font) {
                /* Measure text width to right-align */
                int text_w = 0, text_h = 0;
                TTF_SizeText(scon->menu_font, item->shortcut, &text_w, &text_h);
                int shortcut_x = scon->context_menu_width - text_w - 25;  /* 25px from right edge */
                int shortcut_y = text_y;
                SDL_Color shortcut_shadow = {200, 200, 200, 255};
                ui_render_text_with_shadow(renderer, scon->menu_font, item->shortcut, 
                                           shortcut_x, shortcut_y, shortcut_color, shortcut_shadow);
            } else
#endif
            {
                int shortcut_x = scon->context_menu_width - 80;  /* Approximate for bitmap */
                ui_draw_bitmap_text(renderer, item->shortcut, shortcut_x, text_y, shortcut_color);
            }
        }
        
        /* Draw checkmark */
        if (is_checked) {
            int check_x = scon->context_menu_width - 20;
            int check_y = y_offset + CONTEXT_MENU_ITEM_HEIGHT / 2;
            ui_draw_checkmark(renderer, check_x, check_y, colors->checkmark_color);
        }
        
        /* Draw submenu arrow */
        if (item->has_submenu) {
            int arrow_x = scon->context_menu_width - 15;
            int arrow_y = y_offset + CONTEXT_MENU_ITEM_HEIGHT / 2;
            ui_draw_submenu_arrow(renderer, arrow_x, arrow_y, colors->arrow_color);
        }
    }
    
    SDL_RenderPresent(renderer);
    
    /* Handle submenu display */
    int main_menu_x, main_menu_y;
    SDL_GetWindowPosition(scon->context_menu_window, &main_menu_x, &main_menu_y);
    
    /* Submenu show/hide logic */
    struct {
        bool should_show;
        bool *visible;
        bool *initialized;
        SDL_Window **window;
        SDL_Renderer **renderer;
        int submenu_x;
        int submenu_y;
        int width;
        int height;
        const char **labels;
        const char **icons;
        int item_count;
        int item_height;
        int *hovered;
    } submenus[] = {
        {scon->context_menu_hovered_item == 3, &scon->rotate_submenu_visible, 
         &scon->rotate_submenu_initialized, &scon->rotate_submenu_window, &scon->rotate_submenu_renderer,
         main_menu_x + scon->context_menu_width, main_menu_y + 3 * CONTEXT_MENU_ITEM_HEIGHT,
         ROTATE_SUBMENU_WIDTH, ROTATE_SUBMENU_ITEM_COUNT * ROTATE_SUBMENU_ITEM_HEIGHT,
         rotate_submenu_labels, NULL, ROTATE_SUBMENU_ITEM_COUNT, ROTATE_SUBMENU_ITEM_HEIGHT,
         &scon->rotate_submenu_hovered_item},
        {scon->context_menu_hovered_item == 4, &scon->scale_submenu_visible,
         &scon->scale_submenu_initialized, &scon->scale_submenu_window, &scon->scale_submenu_renderer,
         main_menu_x + scon->context_menu_width, main_menu_y + 4 * CONTEXT_MENU_ITEM_HEIGHT,
         SCALE_SUBMENU_WIDTH, SCALE_SUBMENU_ITEM_COUNT * SCALE_SUBMENU_ITEM_HEIGHT,
         scale_submenu_labels, NULL, SCALE_SUBMENU_ITEM_COUNT, SCALE_SUBMENU_ITEM_HEIGHT,
         &scon->scale_submenu_hovered_item},
        {scon->context_menu_hovered_item == 5, &scon->advanced_submenu_visible,
         &scon->advanced_submenu_initialized, &scon->advanced_submenu_window, &scon->advanced_submenu_renderer,
         main_menu_x + scon->context_menu_width, main_menu_y + 5 * CONTEXT_MENU_ITEM_HEIGHT,
         ADVANCED_SUBMENU_WIDTH, ADVANCED_SUBMENU_ITEM_COUNT * ADVANCED_SUBMENU_ITEM_HEIGHT,
         advanced_submenu_labels, advanced_submenu_icons, ADVANCED_SUBMENU_ITEM_COUNT, ADVANCED_SUBMENU_ITEM_HEIGHT,
         &scon->advanced_submenu_hovered_item},
    };
    
    for (int i = 0; i < 3; i++) {
        if (submenus[i].should_show) {
            if (!*submenus[i].initialized) {
                // Reset grace period BEFORE creating the window to prevent focus check
                // from closing the menu during window creation
                scon->context_menu_open_time = qemu_clock_get_ms(QEMU_CLOCK_REALTIME);
                *submenus[i].window = ui_create_popup_window(scon->context_menu_window, 
                    submenus[i].submenu_x, submenus[i].submenu_y,
                    submenus[i].width, submenus[i].height, scon->always_on_top);
                if (*submenus[i].window) {
                    *submenus[i].renderer = SDL_CreateRenderer(*submenus[i].window, -1, SDL_RENDERER_ACCELERATED);
                    *submenus[i].initialized = true;
                }
            }
            /* Always update position and ensure visibility (avoid hide/show flicker) */
            SDL_SetWindowPosition(*submenus[i].window, submenus[i].submenu_x, submenus[i].submenu_y);
            if (scon->always_on_top) {
                SDL_SetWindowAlwaysOnTop(*submenus[i].window, SDL_TRUE);
            }
            if (!*submenus[i].visible) {
                SDL_ShowWindow(*submenus[i].window);
            }
            SDL_RaiseWindow(*submenus[i].window);
            
            if (*submenus[i].renderer) {
                int submenu_type = SUBMENU_TYPE_ROTATE + i;  /* 0=Rotate, 1=Scale, 2=Advanced */
                /* Determine selected item for scale submenu */
                int scale_selected = -1;
                if (submenu_type == SUBMENU_TYPE_SCALE) {
                    float scale_factors[4] = {1.0f, 0.75f, 0.5f, 0.25f};
                    for (int s = 0; s < 4; s++) {
                        if (fabsf(scon->scale_factor - scale_factors[s]) < 0.01f) {
                            scale_selected = s;
                            break;
                        }
                    }
                }
                /* Get shortcuts for this submenu */
                const char **submenu_shortcuts = NULL;
                if (submenu_type == SUBMENU_TYPE_ADVANCED) {
                    submenu_shortcuts = advanced_submenu_shortcuts;
                }
                draw_submenu_generic(*submenus[i].renderer, submenus[i].width, submenus[i].height,
                    submenus[i].item_count, submenus[i].item_height,
                    submenus[i].labels, submenus[i].icons, submenu_shortcuts,
                    *submenus[i].hovered, scon->menu_font, submenu_type,
                    scale_selected, NULL);  /* selected_item, selected_items: NULL for single selection */
            }
            *submenus[i].visible = true;
        } else if (*submenus[i].visible) {
            if (*submenus[i].window) SDL_HideWindow(*submenus[i].window);
            *submenus[i].visible = false;
            *submenus[i].hovered = -1;
        }
    }
    
    /* Controller submenu (nested under Advanced) */
    if (scon->context_menu_hovered_item == 5 && scon->advanced_submenu_hovered_item == 0 && scon->advanced_submenu_window) {
        /* Build dynamic controller list before showing */
        build_controller_submenu_labels(scon);
        
        int ctrl_x = main_menu_x + scon->context_menu_width + ADVANCED_SUBMENU_WIDTH;
        int ctrl_y = main_menu_y + 5 * CONTEXT_MENU_ITEM_HEIGHT;
        int ctrl_w = CONTROLLER_SUBMENU_WIDTH;
        int ctrl_h = controller_submenu_item_count * CONTROLLER_SUBMENU_ITEM_HEIGHT;
        
        if (!scon->controller_submenu_initialized) {
            // Reset grace period BEFORE creating the window to prevent focus check
            scon->context_menu_open_time = qemu_clock_get_ms(QEMU_CLOCK_REALTIME);
            scon->controller_submenu_window = ui_create_popup_window(scon->context_menu_window,
                ctrl_x, ctrl_y, ctrl_w, ctrl_h, scon->always_on_top);
            if (scon->controller_submenu_window) {
                scon->controller_submenu_renderer = SDL_CreateRenderer(scon->controller_submenu_window, -1, SDL_RENDERER_ACCELERATED);
                scon->controller_submenu_initialized = true;
            }
        } else {
            SDL_SetWindowPosition(scon->controller_submenu_window, ctrl_x, ctrl_y);
            SDL_SetWindowSize(scon->controller_submenu_window, ctrl_w, ctrl_h);
            if (scon->always_on_top) SDL_SetWindowAlwaysOnTop(scon->controller_submenu_window, SDL_TRUE);
            SDL_ShowWindow(scon->controller_submenu_window);
            SDL_RaiseWindow(scon->controller_submenu_window);
        }
        
        if (scon->controller_submenu_renderer) {
            /* Build multi-selection array for controller submenu:
             * - Select the current controller
             * - Select the current dock mode (None/Docked/Floating)
             * This allows two items to be selected simultaneously
             */
            static bool ctrl_selected_items[CONTROLLER_SUBMENU_MAX_ITEMS];
            memset(ctrl_selected_items, 0, sizeof(ctrl_selected_items));
            
            const char *current_controller = tizen_get_current_controller();
            
            // Select current controller
            for (int i = 0; i < cached_controller_count; i++) {
                if (current_controller && g_ascii_strcasecmp(current_controller, cached_controller_list[i]) == 0) {
                    ctrl_selected_items[i] = true;
                    break;
                }
            }
            
            // Select current dock mode (None/Docked/Floating)
            // Note: No separator item anymore, so indices are consecutive
            int none_idx = cached_controller_count;
            int docked_idx = cached_controller_count + 1;
            int floating_idx = cached_controller_count + 2;
            
            if (!scon->sidebar_visible && none_idx < controller_submenu_item_count) {
                ctrl_selected_items[none_idx] = true;  /* None */
            } else if (scon->dock_position != TIZEN_DOCK_NONE && docked_idx < controller_submenu_item_count) {
                ctrl_selected_items[docked_idx] = true;  /* Docked */
            } else if (scon->sidebar_visible && floating_idx < controller_submenu_item_count) {
                ctrl_selected_items[floating_idx] = true;  /* Floating */
            }
            
            draw_submenu_generic(scon->controller_submenu_renderer, ctrl_w, ctrl_h,
                controller_submenu_item_count, CONTROLLER_SUBMENU_ITEM_HEIGHT,
                controller_submenu_labels, NULL, NULL,  /* No shortcuts for controller submenu */
                scon->controller_submenu_hovered_item, scon->menu_font, SUBMENU_TYPE_CONTROLLER,
                -1,  /* selected_item: -1 (use selected_items array instead) */
                ctrl_selected_items);
        }
        scon->controller_submenu_visible = true;
    } else if (scon->controller_submenu_visible) {
        if (scon->controller_submenu_window) SDL_HideWindow(scon->controller_submenu_window);
        scon->controller_submenu_visible = false;
        scon->controller_submenu_hovered_item = -1;
    }
}

/* =============================================================================
 * Menu Show/Hide
 * ============================================================================= */

void tizen_show_context_menu(struct sdl2_console *scon, int x, int y)
{
    if (scon->context_menu_visible) {
        tizen_hide_context_menu(scon);
    }
    
    int window_x, window_y;
    SDL_GetWindowPosition(scon->real_window, &window_x, &window_y);
    int global_x = window_x + x;
    int global_y = window_y + y;
    
    if (!scon->context_menu_initialized) {
        scon->context_menu_window = SDL_CreateWindow(
            "context_menu", global_x, global_y,
            CONTEXT_MENU_WIDTH, CONTEXT_MENU_ITEM_COUNT * CONTEXT_MENU_ITEM_HEIGHT,
            SDL_WINDOW_BORDERLESS | SDL_WINDOW_SKIP_TASKBAR | SDL_WINDOW_POPUP_MENU | SDL_WINDOW_ALLOW_HIGHDPI
        );
        
        if (scon->context_menu_window) {
            scon->context_menu_renderer = SDL_CreateRenderer(scon->context_menu_window, -1, SDL_RENDERER_ACCELERATED);
            scon->context_menu_initialized = true;
            SDL_SetWindowModalFor(scon->context_menu_window, scon->real_window);
            if (scon->always_on_top) {
                SDL_SetWindowAlwaysOnTop(scon->context_menu_window, SDL_TRUE);
            }
        }
    } else {
        SDL_SetWindowPosition(scon->context_menu_window, global_x, global_y);
        if (scon->always_on_top) {
            SDL_SetWindowAlwaysOnTop(scon->context_menu_window, SDL_TRUE);
        }
        SDL_ShowWindow(scon->context_menu_window);
    }
    
    if (scon->context_menu_window) {
        SDL_RaiseWindow(scon->context_menu_window);
        SDL_SetWindowInputFocus(scon->context_menu_window);
    }
    
    scon->context_menu_x = x;
    scon->context_menu_y = y;
    scon->context_menu_width = CONTEXT_MENU_WIDTH;
    scon->context_menu_item_count = CONTEXT_MENU_ITEM_COUNT;
    scon->context_menu_height = CONTEXT_MENU_ITEM_COUNT * CONTEXT_MENU_ITEM_HEIGHT;
    scon->context_menu_hovered_item = -1;
    scon->context_menu_visible = true;
    scon->context_menu_open_time = qemu_clock_get_ms(QEMU_CLOCK_REALTIME);
    
    tizen_draw_context_menu(scon);
}

void tizen_hide_context_menu(struct sdl2_console *scon)
{
    if (scon->context_menu_visible) {
        scon->context_menu_visible = false;
        scon->context_menu_hovered_item = -1;
        /* Reset all elevation values and animation timestamp so animation starts fresh next time */
        for (int i = 0; i < CONTEXT_MENU_ITEM_COUNT; i++) {
            scon->context_menu_item_elevation[i] = 0.0f;
        }
        scon->context_menu_anim_last_time = 0;
        tizen_hide_all_submenus(scon);
        if (scon->context_menu_window) {
            SDL_HideWindow(scon->context_menu_window);
        }
    }
}



/* =============================================================================
 * Event Handling
 * ============================================================================= */

static void handle_submenu_click(struct sdl2_console *scon, SDL_Window *window, 
                                 int item, const char *menu_name, const char **labels)
{
    if (window && item >= 0) {
        LOG_TRACE("[%s] '%s' was pressed\n", menu_name, labels[item]);
        
        // Handle Scale submenu actions
        if (strcmp(menu_name, "Scale") == 0) {
            float scale_factors[SCALE_SUBMENU_ITEM_COUNT] = {1.0f, 0.75f, 0.5f, 0.25f};
            tizen_hide_context_menu(scon);
            tizen_scale_window(scon, scale_factors[item]);
            return;
        }
        
        // Handle Advanced submenu actions
        if (strcmp(menu_name, "Advanced") == 0) {
            if (item == 1) {  // Screenshot
                tizen_hide_context_menu(scon);
                tizen_show_screenshot_dialog(scon);
                return;
            }
            if (item == 2) {  // About
                tizen_hide_context_menu(scon);
                tizen_show_about_window(scon);
                return;
            }
            if (item == 3) {  // Force Reboot
                scon->force_close_dialog_type = FORCE_CLOSE_DIALOG_TYPE_REBOOT;
                tizen_show_force_close_dialog(scon);
                tizen_hide_context_menu(scon);
                tizen_draw_force_close_dialog(scon);
                return;
            }
            if (item == 4) {  // Force Close
                scon->force_close_dialog_type = FORCE_CLOSE_DIALOG_TYPE_CLOSE;
                tizen_show_force_close_dialog(scon);
                tizen_hide_context_menu(scon);
                tizen_draw_force_close_dialog(scon);
                return;
            }
            tizen_hide_context_menu(scon);
            return;
        }
        
        // Handle Rotate submenu actions
        if (strcmp(menu_name, "Rotate") == 0) {
            tizen_hide_context_menu(scon);
            // TODO: Implement rotation if needed
            return;
        }
        
        // Handle Controller Options submenu actions
        if (strcmp(menu_name, "Controller Options") == 0) {
            /* Dynamic menu structure (no separator item):
             * [0..cached_controller_count-1] = Controller names
             * [cached_controller_count] = None
             * [cached_controller_count+1] = Docked
             * [cached_controller_count+2] = Floating
             */
            
            if (item < cached_controller_count && cached_controller_list) {
                /* Controller name selected — switch controller */
                LOG_TRACE("[Controller] '%s' selected — switching controller\n", cached_controller_list[item]);
                tizen_hide_context_menu(scon);
                tizen_set_controller(scon, cached_controller_list[item]);
                return;
            }
            
            /* Check for None/Docked/Floating - no separator item */
            int none_idx = cached_controller_count;
            int docked_idx = cached_controller_count + 1;
            int floating_idx = cached_controller_count + 2;
            
            if (item == none_idx) {  // None — hide the sidebar
                LOG_TRACE("[Controller] 'None' selected — hiding sidebar\n");
                tizen_hide_context_menu(scon);
                tizen_set_sidebar_visible(scon, false);
                return;
            }
            if (item == docked_idx) {  // Docked — show sidebar docked to main window
                LOG_TRACE("[Controller] 'Docked' selected — docking sidebar\n");
                tizen_hide_context_menu(scon);
                tizen_dock_sidebar(scon, TIZEN_DOCK_RIGHT_TOP);
                return;
            }
            if (item == floating_idx) {  // Floating — show sidebar as floating window
                LOG_TRACE("[Controller] 'Floating' selected — undocking sidebar\n");
                tizen_hide_context_menu(scon);
                /* Default floating position: to the right of main window */
                int main_x, main_y, main_w, main_h;
                SDL_GetWindowPosition(scon->real_window, &main_x, &main_y);
                SDL_GetWindowSize(scon->real_window, &main_w, &main_h);
                int float_x = scon->recently_float_x ? scon->recently_float_x : main_x + main_w + 5;
                int float_y = scon->recently_float_y ? scon->recently_float_y : main_y;
                tizen_undock_sidebar(scon, float_x, float_y);
                return;
            }
            tizen_hide_context_menu(scon);
            return;
        }
        
        tizen_hide_context_menu(scon);
    }
}

void tizen_handle_popup_window_event(struct sdl2_console *scon, SDL_Event *ev)
{
    if (!scon->context_menu_visible || !scon->context_menu_window) return;
    
    /* Handle submenu motion events */
    struct {
        SDL_Window *window;
        bool visible;
        int item_height;
        int item_count;
        int *hovered;
        const char *name;
        const char **labels;
    } submenus[] = {
        {scon->rotate_submenu_window, scon->rotate_submenu_visible, ROTATE_SUBMENU_ITEM_HEIGHT, ROTATE_SUBMENU_ITEM_COUNT, &scon->rotate_submenu_hovered_item, "Rotate", rotate_submenu_labels},
        {scon->scale_submenu_window, scon->scale_submenu_visible, SCALE_SUBMENU_ITEM_HEIGHT, SCALE_SUBMENU_ITEM_COUNT, &scon->scale_submenu_hovered_item, "Scale", scale_submenu_labels},
        {scon->advanced_submenu_window, scon->advanced_submenu_visible, ADVANCED_SUBMENU_ITEM_HEIGHT, ADVANCED_SUBMENU_ITEM_COUNT, &scon->advanced_submenu_hovered_item, "Advanced", advanced_submenu_labels},
        {scon->controller_submenu_window, scon->controller_submenu_visible, CONTROLLER_SUBMENU_ITEM_HEIGHT, controller_submenu_item_count, &scon->controller_submenu_hovered_item, "Controller Options", controller_submenu_labels},
    };
    
    for (int i = 0; i < 4; i++) {
        if (submenus[i].window && submenus[i].visible) {
            Uint32 win_id = SDL_GetWindowID(submenus[i].window);
            
            if (ev->type == SDL_MOUSEMOTION && ev->motion.windowID == win_id) {
                int item = ev->motion.y / submenus[i].item_height;
                if (item >= 0 && item < submenus[i].item_count && item != *submenus[i].hovered) {
                    *submenus[i].hovered = item;
                    tizen_draw_context_menu(scon);
                }
            }
            
            if (ev->type == SDL_MOUSEBUTTONDOWN && ev->button.windowID == win_id) {
                int item = ev->button.y / submenus[i].item_height;
                handle_submenu_click(scon, submenus[i].window, item, submenus[i].name, submenus[i].labels);
            }
        }
    }
    
    /* Handle main menu events */
    switch (ev->type) {
    case SDL_MOUSEMOTION:
        if (ev->motion.windowID == SDL_GetWindowID(scon->context_menu_window)) {
            int item = ev->motion.y / CONTEXT_MENU_ITEM_HEIGHT;
            if (item >= 0 && item < scon->context_menu_item_count && item != scon->context_menu_hovered_item) {
                scon->context_menu_hovered_item = item;
                scon->rotate_submenu_hovered_item = -1;
                scon->scale_submenu_hovered_item = -1;
                scon->advanced_submenu_hovered_item = -1;
                scon->controller_submenu_hovered_item = -1;
                tizen_draw_context_menu(scon);
            }
        }
        break;
        
    case SDL_MOUSEBUTTONDOWN:
        /* Main menu click handling is done in ui/sdl2.c:sdl2_poll_events() */
        break;
    }
}

void tizen_handle_context_menu_event(struct sdl2_console *scon, SDL_Event *ev)
{
    if (!scon->context_menu_visible) return;
    
    int window_x, window_y;
    SDL_GetWindowPosition(scon->real_window, &window_x, &window_y);
    
    switch (ev->type) {
    case SDL_MOUSEMOTION: {
        int popup_x = ev->motion.x + window_x;
        int popup_y = ev->motion.y + window_y;
        int popup_win_x, popup_win_y;
        SDL_GetWindowPosition(scon->context_menu_window, &popup_win_x, &popup_win_y);
        
        int local_x = popup_x - popup_win_x;
        int local_y = popup_y - popup_win_y;
        
        if (local_x >= 0 && local_x < scon->context_menu_width &&
            local_y >= 0 && local_y < scon->context_menu_height) {
            int item = local_y / CONTEXT_MENU_ITEM_HEIGHT;
            if (item >= 0 && item < scon->context_menu_item_count && item != scon->context_menu_hovered_item) {
                scon->context_menu_hovered_item = item;
                tizen_draw_context_menu(scon);
            }
        }
        break;
    }
    
    case SDL_MOUSEBUTTONDOWN: {
        int popup_x = ev->button.x + window_x;
        int popup_y = ev->button.y + window_y;
        
        bool in_submenu = ui_is_mouse_in_window(scon->rotate_submenu_window, popup_x, popup_y) ||
                         ui_is_mouse_in_window(scon->scale_submenu_window, popup_x, popup_y) ||
                         ui_is_mouse_in_window(scon->advanced_submenu_window, popup_x, popup_y) ||
                         ui_is_mouse_in_window(scon->controller_submenu_window, popup_x, popup_y);
        
        bool in_main = ui_is_mouse_in_window(scon->context_menu_window, popup_x, popup_y);
        
        if (!in_main && !in_submenu) {
            tizen_hide_context_menu(scon);
        }
        break;
    }
    
    case SDL_KEYDOWN:
        if (ev->key.keysym.sym == SDLK_ESCAPE) {
            tizen_hide_context_menu(scon);
        }
        break;
    }
}


void tizen_show_force_close_dialog(struct sdl2_console *scon)
{
    LOG_TRACE("[Force Close Dialog] Showing dialog...\n");
    
    if (!scon->real_window) {
        LOG_SEVERE("[Force Close Dialog] ERROR: No real_window!\n");
        return;
    }
    
    if (scon->force_close_dialog_visible) {
        tizen_hide_force_close_dialog(scon);
    }
    
    // Calculate center position relative to main window
    int main_x, main_y, main_w, main_h;
    SDL_GetWindowPosition(scon->real_window, &main_x, &main_y);
    SDL_GetWindowSize(scon->real_window, &main_w, &main_h);
    
    int dialog_x = main_x + (main_w - FORCE_CLOSE_DIALOG_WIDTH) / 2;
    int dialog_y = main_y + (main_h - FORCE_CLOSE_DIALOG_HEIGHT) / 2;
    
    LOG_TRACE("[Force Close Dialog] Position: %d, %d\n", dialog_x, dialog_y);
    
    if (!scon->force_close_dialog_initialized) {
        LOG_TRACE("[Force Close Dialog] Creating new window...\n");
        // Create window with high DPI support for sharper rendering
        scon->force_close_dialog_window = SDL_CreateWindow(
            "Tizen Emulator",
            dialog_x, dialog_y,
            FORCE_CLOSE_DIALOG_WIDTH, FORCE_CLOSE_DIALOG_HEIGHT,
            SDL_WINDOW_BORDERLESS | SDL_WINDOW_SKIP_TASKBAR | SDL_WINDOW_ALLOW_HIGHDPI
        );
        
        if (!scon->force_close_dialog_window) {
            LOG_SEVERE("[Force Close Dialog] ERROR: Failed to create window: %s\n", SDL_GetError());
            return;
        }
        LOG_TRACE("[Force Close Dialog] Window created successfully\n");
        
        scon->force_close_dialog_renderer = SDL_CreateRenderer(
            scon->force_close_dialog_window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
        );
        
        if (!scon->force_close_dialog_renderer) {
            LOG_SEVERE("[Force Close Dialog] ERROR: Failed to create renderer: %s\n", SDL_GetError());
            SDL_DestroyWindow(scon->force_close_dialog_window);
            scon->force_close_dialog_window = NULL;
            return;
        }
        LOG_TRACE("[Force Close Dialog] Renderer created successfully\n");
        
        // Enable high-quality rendering
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
        
        // Do NOT use SDL_RenderSetLogicalSize here — it causes the renderer
        // to scale all content, making TTF text look bold and pixelated.
        // The dialog coordinates already match the window size.
        
        scon->force_close_dialog_initialized = true;
        SDL_SetWindowModalFor(scon->force_close_dialog_window, scon->real_window);
        if (scon->always_on_top) {
            SDL_SetWindowAlwaysOnTop(scon->force_close_dialog_window, SDL_TRUE);
        }
        // Explicitly show the newly created window
        SDL_ShowWindow(scon->force_close_dialog_window);
    } else {
        LOG_TRACE("[Force Close Dialog] Reusing existing window...\n");
        SDL_SetWindowPosition(scon->force_close_dialog_window, dialog_x, dialog_y);
        if (scon->always_on_top) {
            SDL_SetWindowAlwaysOnTop(scon->force_close_dialog_window, SDL_TRUE);
        }
        SDL_ShowWindow(scon->force_close_dialog_window);
    }
    
    if (scon->force_close_dialog_window) {
        SDL_RaiseWindow(scon->force_close_dialog_window);
        SDL_SetWindowInputFocus(scon->force_close_dialog_window);
    }
    
    scon->force_close_dialog_hovered_button = -1;
    scon->force_close_dialog_visible = true;
    
    LOG_TRACE("[Force Close Dialog] Drawing dialog...\n");
    tizen_draw_force_close_dialog(scon);
    LOG_TRACE("[Force Close Dialog] Dialog shown\n");
}

void tizen_hide_force_close_dialog(struct sdl2_console *scon)
{
    if (scon->force_close_dialog_visible) {
        scon->force_close_dialog_visible = false;
        scon->force_close_dialog_hovered_button = -1;
        if (scon->force_close_dialog_window) {
            SDL_HideWindow(scon->force_close_dialog_window);
        }
    }
}

void tizen_draw_force_close_dialog(struct sdl2_console *scon)
{
    if (!scon->force_close_dialog_visible || !scon->force_close_dialog_renderer) return;
    
    SDL_Renderer *renderer = scon->force_close_dialog_renderer;
    
    // Dark title bar colors
    SDL_Color title_bg = {60, 60, 60, 255};
    SDL_Color title_text = {255, 255, 255, 255};
    SDL_Color content_bg = {255, 255, 255, 255};
    SDL_Color button_border = {100, 100, 100, 255};
    SDL_Color button_hover_bg = {230, 240, 255, 255};
    SDL_Color text_color = {0, 0, 0, 255};
    
    // Clear and draw background
    SDL_SetRenderDrawColor(renderer, content_bg.r, content_bg.g, content_bg.b, content_bg.a);
    SDL_RenderClear(renderer);
    
    // Draw title bar
    SDL_Rect title_rect = {0, 0, FORCE_CLOSE_DIALOG_WIDTH, 30};
    SDL_SetRenderDrawColor(renderer, title_bg.r, title_bg.g, title_bg.b, title_bg.a);
    SDL_RenderFillRect(renderer, &title_rect);
    
    // Draw title text
#ifdef CONFIG_SDL_TTF
    if (scon->menu_font) {
        SDL_Color title_shadow = {30, 30, 30, 255};
        ui_render_text_with_shadow(renderer, scon->menu_font, "Tizen Emulator", 
                                   10, 7, title_text, title_shadow);
    } else
#endif
    {
        ui_draw_bitmap_text(renderer, "Tizen Emulator", 10, 7, title_text);
    }
    
    // Draw close button (X) in title bar
    int close_x = FORCE_CLOSE_DIALOG_WIDTH - 20;
    int close_y = 8;
    SDL_SetRenderDrawColor(renderer, title_text.r, title_text.g, title_text.b, title_text.a);
    // X shape
    SDL_RenderDrawLine(renderer, close_x, close_y, close_x + 10, close_y + 10);
    SDL_RenderDrawLine(renderer, close_x + 10, close_y, close_x, close_y + 10);
    
    // Draw content background
    SDL_Rect content_rect = {0, 30, FORCE_CLOSE_DIALOG_WIDTH, FORCE_CLOSE_DIALOG_HEIGHT - 30};
    SDL_SetRenderDrawColor(renderer, content_bg.r, content_bg.g, content_bg.b, content_bg.a);
    SDL_RenderFillRect(renderer, &content_rect);
    
    // Draw border around entire dialog
    SDL_Rect border_rect = {0, 0, FORCE_CLOSE_DIALOG_WIDTH, FORCE_CLOSE_DIALOG_HEIGHT};
    SDL_SetRenderDrawColor(renderer, button_border.r, button_border.g, button_border.b, button_border.a);
    SDL_RenderDrawRect(renderer, &border_rect);
    
    // Draw info icon (blue circle with question mark)
    int icon_x = 30;
    int icon_y = 55;
    int icon_radius = 15;
    
    // Draw blue circle
    for (int y = -icon_radius; y <= icon_radius; y++) {
        for (int x = -icon_radius; x <= icon_radius; x++) {
            if (x*x + y*y <= icon_radius*icon_radius) {
                SDL_RenderDrawPoint(renderer, icon_x + x, icon_y + y);
            }
        }
    }
    
    // Draw question mark in white
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    // Question mark body (approximation)
    SDL_RenderDrawLine(renderer, icon_x - 3, icon_y - 7, icon_x + 3, icon_y - 7);
    SDL_RenderDrawLine(renderer, icon_x + 3, icon_y - 7, icon_x + 3, icon_y - 3);
    SDL_RenderDrawLine(renderer, icon_x + 3, icon_y - 3, icon_x, icon_y);
    SDL_RenderDrawLine(renderer, icon_x, icon_y, icon_x, icon_y + 2);
    SDL_RenderDrawPoint(renderer, icon_x, icon_y + 6);
    
    // Draw message text — different for Force Reboot vs Force Close
    const char *message1, *message2;
    if (scon->force_close_dialog_type == FORCE_CLOSE_DIALOG_TYPE_REBOOT) {
        message1 = "If you force the emulator to reboot, it may cause problems.";
        message2 = "Are you sure you want to continue?";
    } else {
        message1 = "If you force stop an emulator, it may cause some problems.";
        message2 = "Are you sure you want to continue?";
    }
    
#ifdef CONFIG_SDL_TTF
    if (scon->menu_font) {
        SDL_Color text_shadow = {180, 180, 180, 255};
        ui_render_text_with_shadow(renderer, scon->menu_font, message1, 
                                   60, 45, text_color, text_shadow);
        ui_render_text_with_shadow(renderer, scon->menu_font, message2, 
                                   60, 62, text_color, text_shadow);
    } else
#endif
    {
        ui_draw_bitmap_text(renderer, message1, 60, 45, text_color);
        ui_draw_bitmap_text(renderer, message2, 60, 62, text_color);
    }
    
    // Draw buttons
    int no_btn_x = FORCE_CLOSE_DIALOG_WIDTH - 180;
    int yes_btn_x = FORCE_CLOSE_DIALOG_WIDTH - 90;
    int btn_y = FORCE_CLOSE_DIALOG_BUTTON_Y;
    
    // No button
    SDL_Rect no_btn_rect = {no_btn_x, btn_y, FORCE_CLOSE_DIALOG_BUTTON_WIDTH, FORCE_CLOSE_DIALOG_BUTTON_HEIGHT};
    bool no_hovered = (scon->force_close_dialog_hovered_button == 0);
    
    if (no_hovered) {
        SDL_SetRenderDrawColor(renderer, button_hover_bg.r, button_hover_bg.g, button_hover_bg.b, button_hover_bg.a);
        SDL_RenderFillRect(renderer, &no_btn_rect);
    } else {
        SDL_SetRenderDrawColor(renderer, content_bg.r, content_bg.g, content_bg.b, content_bg.a);
        SDL_RenderFillRect(renderer, &no_btn_rect);
    }
    
    // Draw dashed border for No button
    SDL_SetRenderDrawColor(renderer, button_border.r, button_border.g, button_border.b, button_border.a);
    for (int i = 0; i < FORCE_CLOSE_DIALOG_BUTTON_WIDTH; i += 4) {
        SDL_RenderDrawPoint(renderer, no_btn_x + i, btn_y);
        SDL_RenderDrawPoint(renderer, no_btn_x + i, btn_y + FORCE_CLOSE_DIALOG_BUTTON_HEIGHT - 1);
    }
    for (int i = 0; i < FORCE_CLOSE_DIALOG_BUTTON_HEIGHT; i += 4) {
        SDL_RenderDrawPoint(renderer, no_btn_x, btn_y + i);
        SDL_RenderDrawPoint(renderer, no_btn_x + FORCE_CLOSE_DIALOG_BUTTON_WIDTH - 1, btn_y + i);
    }
    
    // No button text
#ifdef CONFIG_SDL_TTF
    if (scon->menu_font) {
        SDL_Color btn_shadow = {180, 180, 180, 255};
        ui_render_text_with_shadow(renderer, scon->menu_font, "No", 
                                   no_btn_x + 30, btn_y + 7, text_color, btn_shadow);
    } else
#endif
    {
        ui_draw_bitmap_text(renderer, "No", no_btn_x + 30, btn_y + 7, text_color);
    }
    
    // Yes button
    SDL_Rect yes_btn_rect = {yes_btn_x, btn_y, FORCE_CLOSE_DIALOG_BUTTON_WIDTH, FORCE_CLOSE_DIALOG_BUTTON_HEIGHT};
    bool yes_hovered = (scon->force_close_dialog_hovered_button == 1);
    
    if (yes_hovered) {
        SDL_SetRenderDrawColor(renderer, button_hover_bg.r, button_hover_bg.g, button_hover_bg.b, button_hover_bg.a);
        SDL_RenderFillRect(renderer, &yes_btn_rect);
    } else {
        SDL_SetRenderDrawColor(renderer, content_bg.r, content_bg.g, content_bg.b, content_bg.a);
        SDL_RenderFillRect(renderer, &yes_btn_rect);
    }
    
    // Draw solid border for Yes button
    SDL_SetRenderDrawColor(renderer, button_border.r, button_border.g, button_border.b, button_border.a);
    SDL_RenderDrawRect(renderer, &yes_btn_rect);
    
    // Yes button text
#ifdef CONFIG_SDL_TTF
    if (scon->menu_font) {
        SDL_Color btn_shadow = {180, 180, 180, 255};
        ui_render_text_with_shadow(renderer, scon->menu_font, "Yes", 
                                   yes_btn_x + 28, btn_y + 7, text_color, btn_shadow);
    } else
#endif
    {
        ui_draw_bitmap_text(renderer, "Yes", yes_btn_x + 28, btn_y + 7, text_color);
    }
    
    SDL_RenderPresent(renderer);
}

void tizen_destroy_force_close_dialog(struct sdl2_console *scon)
{
    tizen_hide_force_close_dialog(scon);
    
    if (scon->force_close_dialog_renderer) {
        SDL_DestroyRenderer(scon->force_close_dialog_renderer);
        scon->force_close_dialog_renderer = NULL;
    }
    if (scon->force_close_dialog_window) {
        SDL_DestroyWindow(scon->force_close_dialog_window);
        scon->force_close_dialog_window = NULL;
    }
    scon->force_close_dialog_initialized = false;
}

/* =============================================================================
 * Utility Functions
 * ============================================================================= */

bool tizen_is_point_in_context_menu(struct sdl2_console *scon, int x, int y)
{
    if (!scon->context_menu_visible) return false;
    return ui_is_point_in_rect(x, y, scon->context_menu_x, scon->context_menu_y,
                               scon->context_menu_width, scon->context_menu_height);
}

int tizen_get_context_menu_item_at(struct sdl2_console *scon, int x, int y)
{
    if (!tizen_is_point_in_context_menu(scon, x, y)) return -1;
    int item_index = (y - scon->context_menu_y) / CONTEXT_MENU_ITEM_HEIGHT;
    return (item_index >= 0 && item_index < scon->context_menu_item_count) ? item_index : -1;
}

void tizen_destroy_context_menu(struct sdl2_console *scon)
{
    tizen_hide_context_menu(scon);
    
    /* Destroy all submenu windows */
    struct {
        SDL_Window **window;
        SDL_Renderer **renderer;
        bool *initialized;
    } windows[] = {
        {&scon->rotate_submenu_window, &scon->rotate_submenu_renderer, &scon->rotate_submenu_initialized},
        {&scon->scale_submenu_window, &scon->scale_submenu_renderer, &scon->scale_submenu_initialized},
        {&scon->advanced_submenu_window, &scon->advanced_submenu_renderer, &scon->advanced_submenu_initialized},
        {&scon->controller_submenu_window, &scon->controller_submenu_renderer, &scon->controller_submenu_initialized},
    };
    
    for (int i = 0; i < 4; i++) {
        if (*windows[i].renderer) {
            SDL_DestroyRenderer(*windows[i].renderer);
            *windows[i].renderer = NULL;
        }
        if (*windows[i].window) {
            SDL_DestroyWindow(*windows[i].window);
            *windows[i].window = NULL;
        }
        *windows[i].initialized = false;
    }
}

/* =============================================================================
 * Polling-based Event Handling
 * ============================================================================= */

/* Static state for force close dialog polling */
static Uint32 fc_prev_mouse_state = 0;

/* Static state for about window polling */
static Uint32 about_prev_mouse_state = 0;

/* Static state for context menu polling */
static Uint32 cm_prev_mouse_state = 0;

void tizen_handle_context_menu_polling(struct sdl2_console *scon)
{
    /* --- Force Close Dialog Polling --- */
    if (scon->force_close_dialog_visible && scon->force_close_dialog_window) {
        int global_mouse_x, global_mouse_y;
        Uint32 mouse_state = SDL_GetGlobalMouseState(&global_mouse_x, &global_mouse_y);
        bool fc_mouse_clicked = (fc_prev_mouse_state == 0 && (mouse_state & SDL_BUTTON_LMASK));
        fc_prev_mouse_state = mouse_state;
        
        int win_x, win_y;
        SDL_GetWindowPosition(scon->force_close_dialog_window, &win_x, &win_y);
        int local_x = global_mouse_x - win_x;
        int local_y = global_mouse_y - win_y;
        
        bool in_dialog = (local_x >= 0 && local_x < FORCE_CLOSE_DIALOG_WIDTH &&
                          local_y >= 0 && local_y < FORCE_CLOSE_DIALOG_HEIGHT);
        
        if (in_dialog) {
            if (fc_mouse_clicked && local_y < 30 && local_x >= FORCE_CLOSE_DIALOG_WIDTH - 25) {
                tizen_hide_force_close_dialog(scon);
            }
            
            int no_btn_x = FORCE_CLOSE_DIALOG_WIDTH - 180;
            int yes_btn_x = FORCE_CLOSE_DIALOG_WIDTH - 90;
            int btn_y = FORCE_CLOSE_DIALOG_BUTTON_Y;
            
            if (local_x >= no_btn_x && local_x < no_btn_x + FORCE_CLOSE_DIALOG_BUTTON_WIDTH &&
                local_y >= btn_y && local_y < btn_y + FORCE_CLOSE_DIALOG_BUTTON_HEIGHT) {
                if (fc_mouse_clicked) {
                    tizen_hide_force_close_dialog(scon);
                } else if (scon->force_close_dialog_hovered_button != 0) {
                    scon->force_close_dialog_hovered_button = 0;
                    tizen_draw_force_close_dialog(scon);
                }
            } else if (local_x >= yes_btn_x && local_x < yes_btn_x + FORCE_CLOSE_DIALOG_BUTTON_WIDTH &&
                       local_y >= btn_y && local_y < btn_y + FORCE_CLOSE_DIALOG_BUTTON_HEIGHT) {
                if (fc_mouse_clicked) {
                    if (scon->force_close_dialog_type == FORCE_CLOSE_DIALOG_TYPE_REBOOT) {
                        tizen_hide_force_close_dialog(scon);
                        send_shutdown_request(ECS_SYSTEM_ACTION_REBOOT);
                        if (!scon->force_reboot_timer) {
                            scon->force_reboot_timer = timer_new_ms(QEMU_CLOCK_REALTIME,
                                force_reboot_timer_cb, scon);
                        }
                        timer_mod(scon->force_reboot_timer,
                            qemu_clock_get_ms(QEMU_CLOCK_REALTIME) + HARDWARE_REBOOT_INTERVAL_MS);
                    } else {
                        tizen_hide_force_close_dialog(scon);
                        exit(0);
                    }
                } else if (scon->force_close_dialog_hovered_button != 1) {
                    scon->force_close_dialog_hovered_button = 1;
                    tizen_draw_force_close_dialog(scon);
                }
            } else if (scon->force_close_dialog_hovered_button != -1) {
                scon->force_close_dialog_hovered_button = -1;
                tizen_draw_force_close_dialog(scon);
            }
        } else if (scon->force_close_dialog_hovered_button != -1) {
            scon->force_close_dialog_hovered_button = -1;
            tizen_draw_force_close_dialog(scon);
        }
    }
    
    /* --- About Window Polling --- */
    if (scon->about_window_visible && scon->about_window) {
        int global_mouse_x, global_mouse_y;
        Uint32 mouse_state = SDL_GetGlobalMouseState(&global_mouse_x, &global_mouse_y);
        bool about_mouse_clicked = (about_prev_mouse_state == 0 && (mouse_state & SDL_BUTTON_LMASK));
        about_prev_mouse_state = mouse_state;
        
        int win_x, win_y;
        SDL_GetWindowPosition(scon->about_window, &win_x, &win_y);
        int local_x = global_mouse_x - win_x;
        int local_y = global_mouse_y - win_y;
        
        bool in_about = (local_x >= 0 && local_x < ABOUT_WINDOW_WIDTH &&
                         local_y >= 0 && local_y < ABOUT_WINDOW_HEIGHT);
        
        if (in_about) {
            int btn_x = ABOUT_WINDOW_WIDTH - ABOUT_CLOSE_BTN_WIDTH - 20;
            bool on_close_btn = (local_x >= btn_x && local_x < btn_x + ABOUT_CLOSE_BTN_WIDTH &&
                                 local_y >= ABOUT_CLOSE_BTN_Y && local_y < ABOUT_CLOSE_BTN_Y + ABOUT_CLOSE_BTN_HEIGHT);
            int grid_y = ABOUT_HEADER_HEIGHT + 15;
            int row_height = 24;
            int value_x = 150;
            int link_row_y = grid_y + 3 * row_height;
            bool on_link = (local_x >= value_x && local_y >= link_row_y && local_y < link_row_y + row_height);
            
            if (on_close_btn && about_mouse_clicked) {
                tizen_hide_about_window(scon);
            } else if (on_link && about_mouse_clicked) {
                SDL_OpenURL("https://developer.tizen.org");
            } else {
                bool new_hover = on_close_btn;
                if (scon->about_window_close_hovered != new_hover) {
                    scon->about_window_close_hovered = new_hover;
                    tizen_draw_about_window(scon);
                }
            }
        } else if (scon->about_window_close_hovered) {
            scon->about_window_close_hovered = false;
            tizen_draw_about_window(scon);
        }
    }
    
    /* --- Context Menu Polling --- */
    if (scon->context_menu_visible && scon->context_menu_window) {
        int global_mouse_x, global_mouse_y;
        Uint32 mouse_state = SDL_GetGlobalMouseState(&global_mouse_x, &global_mouse_y);
        bool mouse_clicked = (cm_prev_mouse_state == 0 && (mouse_state & SDL_BUTTON_LMASK));
        cm_prev_mouse_state = mouse_state;
        
        bool in_submenu = false;
        
        /* Check rotate submenu */
        if (scon->rotate_submenu_window && scon->rotate_submenu_visible) {
            int win_x, win_y, win_w, win_h;
            SDL_GetWindowPosition(scon->rotate_submenu_window, &win_x, &win_y);
            SDL_GetWindowSize(scon->rotate_submenu_window, &win_w, &win_h);
            if (global_mouse_x >= win_x && global_mouse_x < win_x + win_w &&
                global_mouse_y >= win_y && global_mouse_y < win_y + win_h) {
                in_submenu = true;
                if (scon->context_menu_hovered_item != 3) scon->context_menu_hovered_item = 3;
                int local_y = global_mouse_y - win_y;
                int item = local_y / ROTATE_SUBMENU_ITEM_HEIGHT;
                if (item >= 0 && item < ROTATE_SUBMENU_ITEM_COUNT) {
                    if (mouse_clicked) {
                        tizen_hide_context_menu(scon);
                    } else if (item != scon->rotate_submenu_hovered_item) {
                        scon->rotate_submenu_hovered_item = item;
                        tizen_draw_context_menu(scon);
                    }
                }
            }
        }
        
        /* Check scale submenu */
        if (!in_submenu && scon->scale_submenu_window && scon->scale_submenu_visible) {
            int win_x, win_y, win_w, win_h;
            SDL_GetWindowPosition(scon->scale_submenu_window, &win_x, &win_y);
            SDL_GetWindowSize(scon->scale_submenu_window, &win_w, &win_h);
            if (global_mouse_x >= win_x && global_mouse_x < win_x + win_w &&
                global_mouse_y >= win_y && global_mouse_y < win_y + win_h) {
                in_submenu = true;
                if (scon->context_menu_hovered_item != 4) scon->context_menu_hovered_item = 4;
                int local_y = global_mouse_y - win_y;
                int item = local_y / SCALE_SUBMENU_ITEM_HEIGHT;
                if (item >= 0 && item < SCALE_SUBMENU_ITEM_COUNT) {
                    if (mouse_clicked) {
                        tizen_hide_context_menu(scon);
                        float scale_factors[SCALE_SUBMENU_ITEM_COUNT] = {1.0f, 0.75f, 0.5f, 0.25f};
                        tizen_scale_window(scon, scale_factors[item]);
                    } else if (item != scon->scale_submenu_hovered_item) {
                        scon->scale_submenu_hovered_item = item;
                        tizen_draw_context_menu(scon);
                    }
                }
            }
        }
        
        /* Check advanced submenu */
        if (!in_submenu && scon->advanced_submenu_window && scon->advanced_submenu_visible) {
            int win_x, win_y, win_w, win_h;
            SDL_GetWindowPosition(scon->advanced_submenu_window, &win_x, &win_y);
            SDL_GetWindowSize(scon->advanced_submenu_window, &win_w, &win_h);
            if (global_mouse_x >= win_x && global_mouse_x < win_x + win_w &&
                global_mouse_y >= win_y && global_mouse_y < win_y + win_h) {
                in_submenu = true;
                if (scon->context_menu_hovered_item != 5) scon->context_menu_hovered_item = 5;
                int local_y = global_mouse_y - win_y;
                int item = local_y / ADVANCED_SUBMENU_ITEM_HEIGHT;
                if (item >= 0 && item < ADVANCED_SUBMENU_ITEM_COUNT) {
                    if (mouse_clicked) {
                        if (item == 1) { tizen_hide_context_menu(scon); tizen_show_screenshot_dialog(scon); }
                        else if (item == 2) { tizen_hide_context_menu(scon); tizen_show_about_window(scon); }
                        else if (item == 3) {
                            scon->force_close_dialog_type = FORCE_CLOSE_DIALOG_TYPE_REBOOT;
                            tizen_show_force_close_dialog(scon);
                            tizen_hide_context_menu(scon);
                            tizen_draw_force_close_dialog(scon);
                        } else if (item == 4) {
                            scon->force_close_dialog_type = FORCE_CLOSE_DIALOG_TYPE_CLOSE;
                            tizen_show_force_close_dialog(scon);
                            tizen_hide_context_menu(scon);
                            tizen_draw_force_close_dialog(scon);
                        } else { tizen_hide_context_menu(scon); }
                    } else if (item != scon->advanced_submenu_hovered_item) {
                        scon->advanced_submenu_hovered_item = item;
                        scon->controller_submenu_hovered_item = -1;
                        tizen_draw_context_menu(scon);
                    }
                }
            }
        }
        
        /* Check controller submenu */
        if (!in_submenu && scon->controller_submenu_window && scon->controller_submenu_visible) {
            int win_x, win_y, win_w, win_h;
            SDL_GetWindowPosition(scon->controller_submenu_window, &win_x, &win_y);
            SDL_GetWindowSize(scon->controller_submenu_window, &win_w, &win_h);
            if (global_mouse_x >= win_x && global_mouse_x < win_x + win_w &&
                global_mouse_y >= win_y && global_mouse_y < win_y + win_h) {
                in_submenu = true;
                if (scon->context_menu_hovered_item != 5) scon->context_menu_hovered_item = 5;
                if (scon->advanced_submenu_hovered_item != 0) scon->advanced_submenu_hovered_item = 0;
                int local_y = global_mouse_y - win_y;
                int item = local_y / CONTROLLER_SUBMENU_ITEM_HEIGHT;
                if (item >= 0 && item < controller_submenu_item_count) {
                    if (mouse_clicked) {
                        tizen_hide_context_menu(scon);
                        
                        /* Check if it's a controller name or an option (None/Docked/Floating) */
                        /* Menu structure (no separator item):
                         * [0..cached_controller_count-1] = Controller names
                         * [cached_controller_count] = None
                         * [cached_controller_count+1] = Docked
                         * [cached_controller_count+2] = Floating
                         */
                        if (item < cached_controller_count) {
                            /* Controller name selected — switch controller */
                            LOG_INFO("Controller selected: %s\n", cached_controller_list[item]);
                            tizen_set_controller(scon, cached_controller_list[item]);
                        } else {
                            /* Check for None/Docked/Floating */
                            int none_idx = cached_controller_count;
                            int docked_idx = cached_controller_count + 1;
                            int floating_idx = cached_controller_count + 2;
                            
                            if (item == none_idx) {
                                /* None — hide sidebar */
                                tizen_set_sidebar_visible(scon, false);
                            } else if (item == docked_idx) {
                                /* Docked — dock sidebar to main window */
                                tizen_dock_sidebar(scon, TIZEN_DOCK_RIGHT_TOP);
                            } else if (item == floating_idx) {
                                /* Floating — undock sidebar */
                                int main_x, main_y, main_w, main_h;
                                SDL_GetWindowPosition(scon->real_window, &main_x, &main_y);
                                SDL_GetWindowSize(scon->real_window, &main_w, &main_h);
                                int float_x = scon->recently_float_x ? scon->recently_float_x : main_x + main_w + 5;
                                int float_y = scon->recently_float_y ? scon->recently_float_y : main_y;
                                tizen_undock_sidebar(scon, float_x, float_y);
                            }
                        }
                    } else if (item != scon->controller_submenu_hovered_item) {
                        scon->controller_submenu_hovered_item = item;
                        tizen_draw_context_menu(scon);
                    }
                }
            }
        }
        
        /* If not in submenu, check main menu */
        if (!in_submenu) {
            int popup_x, popup_y;
            SDL_GetWindowPosition(scon->context_menu_window, &popup_x, &popup_y);
            int local_x = global_mouse_x - popup_x;
            int local_y = global_mouse_y - popup_y;
            
            bool in_main_menu = (local_x >= 0 && local_x < scon->context_menu_width &&
                                local_y >= 0 && local_y < scon->context_menu_height);
            
            if (in_main_menu) {
                int item = local_y / CONTEXT_MENU_ITEM_HEIGHT;
                if (item >= 0 && item < scon->context_menu_item_count) {
                    if (mouse_clicked) {
                        switch (item) {
                        case 0: tizen_hide_context_menu(scon); tizen_show_detailed_info(scon); break;
                        case 1: {
                            scon->always_on_top = !scon->always_on_top;
                            if (scon->always_on_top) {
                                SDL_SetWindowAlwaysOnTop(scon->real_window, SDL_TRUE);
                                SDL_Window *wins[] = {scon->context_menu_window, scon->rotate_submenu_window,
                                    scon->scale_submenu_window, scon->advanced_submenu_window, scon->controller_submenu_window};
                                for (int w = 0; w < 5; w++) if (wins[w]) { SDL_SetWindowAlwaysOnTop(wins[w], SDL_TRUE); SDL_RaiseWindow(wins[w]); }
                            } else {
                                SDL_SetWindowAlwaysOnTop(scon->real_window, SDL_FALSE);
                                SDL_Window *wins[] = {scon->context_menu_window, scon->rotate_submenu_window,
                                    scon->scale_submenu_window, scon->advanced_submenu_window, scon->controller_submenu_window};
                                for (int w = 0; w < 5; w++) if (wins[w]) SDL_SetWindowAlwaysOnTop(wins[w], SDL_FALSE);
                            }
                            tizen_draw_context_menu(scon);
                            break;
                        }
                        case 2: {
                            tizen_hide_context_menu(scon);
                            scon->move_mode_active = true;
                            scon->move_waiting_for_click = true;
                            static SDL_Cursor *move_cursor = NULL;
                            if (!move_cursor) move_cursor = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_SIZEALL);
                            if (move_cursor) SDL_SetCursor(move_cursor);
                            SDL_ShowCursor(SDL_ENABLE);
                            break;
                        }
                        case 6: tizen_hide_context_menu(scon); openShell(get_vm_name()); break;
                        case 7: tizen_hide_context_menu(scon); slotControlPanel(); break;
                        case 8: {
                            tizen_hide_context_menu(scon);
                            maru_hwkey_event(KEY_PRESSED, HARD_KEY_POWER);
                            usleep(3000000);
                            break;
                        }
                        default: tizen_hide_context_menu(scon); break;
                        }
                    } else if (item != scon->context_menu_hovered_item) {
                        scon->context_menu_hovered_item = item;
                        scon->rotate_submenu_hovered_item = -1;
                        scon->scale_submenu_hovered_item = -1;
                        scon->advanced_submenu_hovered_item = -1;
                        scon->controller_submenu_hovered_item = -1;
                        tizen_draw_context_menu(scon);
                    }
                }
            } else {
                bool any_submenu_visible = scon->rotate_submenu_visible || scon->scale_submenu_visible ||
                                          scon->advanced_submenu_visible || scon->controller_submenu_visible;
                if (!any_submenu_visible && scon->context_menu_hovered_item != -1) {
                    scon->context_menu_hovered_item = -1;
                    tizen_draw_context_menu(scon);
                }
            }
        }
    }
}
