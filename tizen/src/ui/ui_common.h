/*
 * Tizen QEMU UI Common Definitions
 * 
 * Shared definitions, structures, and constants for Tizen UI components
 */

#ifndef TIZEN_UI_COMMON_H
#define TIZEN_UI_COMMON_H

#include <SDL2/SDL.h>

#ifdef CONFIG_SDL_IMAGE
#include <SDL2/SDL_image.h>
#endif

#ifdef CONFIG_SDL_TTF
#include <SDL2/SDL_ttf.h>
#endif

/* =============================================================================
 * Color Definitions
 * ============================================================================= */

typedef struct {
    SDL_Color bg_color;
    SDL_Color border_color;
    SDL_Color hover_bg;
    SDL_Color hover_border;
    SDL_Color text_color;
    SDL_Color text_shadow;
    SDL_Color arrow_color;
    SDL_Color checkmark_color;
    SDL_Color separator_light;
    SDL_Color separator_dark;
} UIColorScheme;

/* Default color scheme for menus */
static const UIColorScheme ui_default_colors = {
    .bg_color = {255, 255, 255, 255},        /* White background */
    .border_color = {100, 100, 100, 255},    /* Gray border */
    .hover_bg = {200, 225, 255, 255},        /* Light blue for hover */
    .hover_border = {0, 120, 215, 255},      /* Blue selection border */
    .text_color = {0, 0, 0, 255},            /* Black text */
    .text_shadow = {180, 180, 180, 255},     /* Gray shadow */
    .arrow_color = {100, 100, 100, 255},     /* Gray arrow */
    .checkmark_color = {0, 150, 0, 255},     /* Green checkmark */
    .separator_light = {255, 255, 255, 255}, /* Light separator line */
    .separator_dark = {180, 180, 180, 255}   /* Dark separator line */
};

/* Detailed info window colors */
static const UIColorScheme ui_info_colors = {
    .bg_color = {255, 255, 255, 255},        /* White background */
    .border_color = {200, 200, 200, 255},    /* Light gray border */
    .hover_bg = {245, 245, 245, 255},        /* Alternating row background */
    .hover_border = {0, 120, 215, 255},      /* Header color */
    .text_color = {33, 33, 33, 255},         /* Dark gray text */
    .text_shadow = {255, 255, 255, 255},     /* White header text */
    .arrow_color = {0, 120, 215, 255},       /* Header background */
    .checkmark_color = {80, 80, 80, 255},    /* Table header text */
    .separator_light = {240, 240, 240, 255}, /* Scrollbar background */
    .separator_dark = {180, 180, 180, 255}   /* Scrollbar thumb */
};

/* =============================================================================
 * Menu Data Structures
 * ============================================================================= */

typedef struct {
    const char *label;
    const char *icon;
    bool has_submenu;
    bool has_checkmark;
    int submenu_index;  /* Index into submenu array if has_submenu is true */
    const char *shortcut;  /* Keyboard shortcut hint (e.g., "Ctrl+Shift+F1") */
} MenuItem;

typedef struct {
    const char **labels;
    const char **icons;
    int item_count;
    int item_height;
    int width;
} SubmenuDef;

/* =============================================================================
 * Common UI Dimensions
 * ============================================================================= */

/* Context menu dimensions */
#define CONTEXT_MENU_WIDTH           270
#define CONTEXT_MENU_ITEM_HEIGHT     28
#define CONTEXT_MENU_ITEM_COUNT      9

/* Submenu dimensions */
#define ROTATE_SUBMENU_WIDTH         160
#define ROTATE_SUBMENU_ITEM_HEIGHT   28
#define ROTATE_SUBMENU_ITEM_COUNT    4

#define SCALE_SUBMENU_WIDTH          100
#define SCALE_SUBMENU_ITEM_HEIGHT    28
#define SCALE_SUBMENU_ITEM_COUNT     4

#define ADVANCED_SUBMENU_WIDTH       250
#define ADVANCED_SUBMENU_ITEM_HEIGHT 28
#define ADVANCED_SUBMENU_ITEM_COUNT  5

#define CONTROLLER_SUBMENU_WIDTH     180
#define CONTROLLER_SUBMENU_ITEM_HEIGHT 28
#define CONTROLLER_SUBMENU_MAX_ITEMS  20  /* Max controller items + None, Docked, Floating, separator */

/* Detailed info window dimensions */
#define DETAILED_INFO_WIDTH          500
#define DETAILED_INFO_HEIGHT         450
#define DETAILED_INFO_ROW_HEIGHT     28
#define DETAILED_INFO_HEADER_HEIGHT  40
#define DETAILED_INFO_TABLE_HEADER   30
#define DETAILED_INFO_PADDING        10
#define SCROLLBAR_WIDTH              12

/* Icon sizes */
#define MENU_ICON_SIZE               15
#define SUBMENU_ICON_SIZE            15

/* =============================================================================
 * Resource Path Helpers
 * ============================================================================= */

/**
 * Get the absolute path to a resource file based on the emulator binary location.
 * This ensures resources can be found regardless of the current working directory.
 * 
 * @param relative_path: Path relative to the binary directory
 * @return: Newly allocated string with absolute path, must be freed by caller
 */
char *ui_get_resource_path(const char *relative_path);

/**
 * Load an image surface from a resource path, searching multiple locations.
 * Tries: 1) Absolute path based on binary location, 2) Relative path, 3) Alternate paths
 * 
 * @param relative_path: Path relative to the resource directory
 * @return: SDL_Surface* or NULL if not found (caller must free with SDL_FreeSurface)
 */
SDL_Surface *ui_load_image_surface(const char *relative_path);

/**
 * Load a texture from a resource path, searching multiple locations.
 * 
 * @param renderer: SDL renderer to create texture for
 * @param relative_path: Path relative to the resource directory
 * @return: SDL_Texture* or NULL if not found (caller must free with SDL_DestroyTexture)
 */
SDL_Texture *ui_load_texture(SDL_Renderer *renderer, const char *relative_path);

/* =============================================================================
 * Drawing Functions
 * ============================================================================= */

/* Border and separator drawing */
void ui_draw_decorated_border(SDL_Renderer *renderer, SDL_Rect *rect, 
                              SDL_Color color, int edge);
void ui_draw_etched_separator(SDL_Renderer *renderer, int x1, int y, int x2);

/* Text rendering */
void ui_draw_bitmap_text(SDL_Renderer *renderer, const char *text, 
                         int x, int y, SDL_Color color);

#ifdef CONFIG_SDL_TTF
void ui_render_text_with_shadow(SDL_Renderer *renderer, TTF_Font *font,
                                const char *text, int x, int y,
                                SDL_Color text_color, SDL_Color shadow_color);
#endif

/* Icon rendering */
void ui_draw_icon(SDL_Renderer *renderer, const char *icon_name, 
                  int x, int y, int size);

/* Special symbol drawing */
void ui_draw_checkmark(SDL_Renderer *renderer, int x, int y, SDL_Color color);
void ui_draw_submenu_arrow(SDL_Renderer *renderer, int x, int y, SDL_Color color);

/* Menu item drawing */
void ui_draw_menu_item(SDL_Renderer *renderer, int index, int y_offset,
                       const char *label, const char *icon,
                       bool is_hovered, bool has_submenu, bool is_checked,
                       int menu_width, int item_height,
                       const UIColorScheme *colors
#ifdef CONFIG_SDL_TTF
                       , TTF_Font *font
#endif
                       );

/* Window management */
SDL_Window *ui_create_popup_window(SDL_Window *parent, int x, int y, 
                                   int width, int height, bool always_on_top);
void ui_set_window_always_on_top(SDL_Window *window, bool enabled);

/* Mouse position helpers */
bool ui_is_point_in_rect(int x, int y, int rect_x, int rect_y, 
                         int rect_w, int rect_h);
bool ui_is_mouse_in_window(SDL_Window *window, int global_x, int global_y);

#endif /* TIZEN_UI_COMMON_H */