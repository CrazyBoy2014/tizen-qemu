/*
 * Tizen QEMU UI Common Implementation
 * 
 * Shared drawing functions and utilities for Tizen UI components
 */

#include "qemu/osdep.h"
#include "ui_common.h"
#include "tizen/src/emul_state.h"

#ifdef CONFIG_SDL_IMAGE
#include <SDL2/SDL_image.h>
#endif

/* =============================================================================
 * Resource Path Helper
 * ============================================================================= */

/*
 * Get the absolute path to a resource file based on the emulator binary location.
 * This ensures resources can be found regardless of the current working directory.
 * 
 * @param relative_path: Path relative to the binary directory (e.g., "tizen/src/ui/resource/icons/icon.png")
 * @return: Newly allocated string with absolute path, must be freed by caller
 */
char *ui_get_resource_path(const char *relative_path)
{
    if (!relative_path) {
        return NULL;
    }
    
    /* Try get_bin_path() first (Tizen emulator specific) */
    const char *bin_dir = get_bin_path();
    
    if (bin_dir && bin_dir[0] != '\0') {
        /* Build absolute path from binary directory */
        char *absolute_path = g_build_filename(bin_dir, relative_path, NULL);
        if (absolute_path) {
            /* Check if file exists */
            if (g_file_test(absolute_path, G_FILE_TEST_EXISTS)) {
                return absolute_path;
            }
            g_free(absolute_path);
        }
    }
    
    /* Fallback: Try SDL_GetBasePath() */
    char *sdl_base = SDL_GetBasePath();
    if (sdl_base) {
        char *absolute_path = g_build_filename(sdl_base, relative_path, NULL);
        SDL_free(sdl_base);
        if (absolute_path && g_file_test(absolute_path, G_FILE_TEST_EXISTS)) {
            return absolute_path;
        }
        if (absolute_path) {
            g_free(absolute_path);
        }
    }
    
    /* Last resort: return the relative path as-is */
    return g_strdup(relative_path);
}

/*
 * Load an image surface from a resource path, searching multiple locations.
 * This function tries multiple strategies to find the image:
 * 1. Absolute path based on binary location
 * 2. Relative path from current working directory
 * 
 * @param relative_path: Path relative to the resource directory
 * @return: SDL_Surface* or NULL if not found
 */
SDL_Surface *ui_load_image_surface(const char *relative_path)
{
    if (!relative_path) {
        return NULL;
    }
    
    SDL_Surface *surface = NULL;
    
#ifdef CONFIG_SDL_IMAGE
    /* Try absolute path first */
    char *absolute_path = ui_get_resource_path(relative_path);
    if (absolute_path) {
        surface = IMG_Load(absolute_path);
        if (surface) {
            g_free(absolute_path);
            return surface;
        }
        g_free(absolute_path);
    }
    
    /* Try relative path as fallback */
    surface = IMG_Load(relative_path);
    if (surface) {
        return surface;
    }
    
    /* Try with ../tizen prefix for source tree builds */
    char *alt_path = g_strdup_printf("../%s", relative_path);
    surface = IMG_Load(alt_path);
    g_free(alt_path);
    if (surface) {
        return surface;
    }
#else
    /* Without SDL_image, try BMP loading */
    char *absolute_path = ui_get_resource_path(relative_path);
    if (absolute_path) {
        surface = SDL_LoadBMP(absolute_path);
        if (surface) {
            g_free(absolute_path);
            return surface;
        }
        g_free(absolute_path);
    }
    
    surface = SDL_LoadBMP(relative_path);
#endif
    
    return surface;
}

/*
 * Load a texture from a resource path, searching multiple locations.
 * 
 * @param renderer: SDL renderer to create texture for
 * @param relative_path: Path relative to the resource directory
 * @return: SDL_Texture* or NULL if not found
 */
SDL_Texture *ui_load_texture(SDL_Renderer *renderer, const char *relative_path)
{
    if (!renderer || !relative_path) {
        return NULL;
    }
    
    SDL_Texture *texture = NULL;
    
#ifdef CONFIG_SDL_IMAGE
    /* Try absolute path first */
    char *absolute_path = ui_get_resource_path(relative_path);
    if (absolute_path) {
        texture = IMG_LoadTexture(renderer, absolute_path);
        if (texture) {
            g_free(absolute_path);
            return texture;
        }
        g_free(absolute_path);
    }
    
    /* Try relative path as fallback */
    texture = IMG_LoadTexture(renderer, relative_path);
    if (texture) {
        return texture;
    }
    
    /* Try with ../tizen prefix for source tree builds */
    char *alt_path = g_strdup_printf("../%s", relative_path);
    texture = IMG_LoadTexture(renderer, alt_path);
    g_free(alt_path);
    if (texture) {
        return texture;
    }
#endif
    
    return texture;
}

/* =============================================================================
 * Bitmap Font Data
 * ============================================================================= */

/* Uppercase letters A-Z */
static const unsigned char font_data_alpha[26][7] = {
    {0x7C, 0x82, 0x82, 0x82, 0x82, 0x82, 0x7C}, /* A */
    {0xFE, 0x82, 0x82, 0xFE, 0x82, 0x82, 0xFE}, /* B */
    {0x7C, 0x82, 0x80, 0x80, 0x80, 0x82, 0x7C}, /* C */
    {0xFC, 0x82, 0x82, 0x82, 0x82, 0x82, 0xFC}, /* D */
    {0xFE, 0x80, 0x80, 0xFC, 0x80, 0x80, 0xFE}, /* E */
    {0xFE, 0x80, 0x80, 0xFC, 0x80, 0x80, 0x80}, /* F */
    {0x7C, 0x82, 0x80, 0x8E, 0x82, 0x82, 0x7C}, /* G */
    {0x82, 0x82, 0x82, 0xFE, 0x82, 0x82, 0x82}, /* H */
    {0x7E, 0x10, 0x10, 0x10, 0x10, 0x10, 0x7E}, /* I */
    {0x3E, 0x08, 0x08, 0x08, 0x08, 0x88, 0x70}, /* J */
    {0x82, 0x84, 0x88, 0xF0, 0x88, 0x84, 0x82}, /* K */
    {0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0xFE}, /* L */
    {0x82, 0xC6, 0xAA, 0x92, 0x82, 0x82, 0x82}, /* M */
    {0x82, 0xC2, 0xA2, 0x92, 0x8A, 0x86, 0x82}, /* N */
    {0x7C, 0x82, 0x82, 0x82, 0x82, 0x82, 0x7C}, /* O */
    {0xFE, 0x82, 0x82, 0xFE, 0x80, 0x80, 0x80}, /* P */
    {0x7C, 0x82, 0x82, 0x82, 0x8A, 0x84, 0x7A}, /* Q */
    {0xFE, 0x82, 0x82, 0xFE, 0x88, 0x84, 0x82}, /* R */
    {0x7C, 0x82, 0x80, 0x7C, 0x02, 0x82, 0x7C}, /* S */
    {0xFE, 0x92, 0x10, 0x10, 0x10, 0x10, 0x10}, /* T */
    {0x82, 0x82, 0x82, 0x82, 0x82, 0x82, 0x7C}, /* U */
    {0x82, 0x82, 0x82, 0x82, 0x82, 0x44, 0x38}, /* V */
    {0x82, 0x82, 0x82, 0x92, 0x92, 0xD6, 0x82}, /* W */
    {0x82, 0x44, 0x28, 0x10, 0x28, 0x44, 0x82}, /* X */
    {0x82, 0x82, 0x44, 0x28, 0x10, 0x10, 0x10}, /* Y */
    {0xFE, 0x04, 0x08, 0x10, 0x20, 0x40, 0xFE}  /* Z */
};

/* Numbers 0-9 */
static const unsigned char font_data_num[10][7] = {
    {0x7C, 0x82, 0x8A, 0x92, 0x82, 0x82, 0x7C}, /* 0 */
    {0x10, 0x30, 0x10, 0x10, 0x10, 0x10, 0x10}, /* 1 */
    {0x7C, 0x82, 0x02, 0x0C, 0x30, 0x40, 0xFE}, /* 2 */
    {0x7C, 0x82, 0x02, 0x1C, 0x02, 0x82, 0x7C}, /* 3 */
    {0x0C, 0x14, 0x24, 0x44, 0xFE, 0x04, 0x04}, /* 4 */
    {0xFE, 0x80, 0xFC, 0x02, 0x02, 0x82, 0x7C}, /* 5 */
    {0x3C, 0x40, 0x80, 0xFC, 0x82, 0x82, 0x7C}, /* 6 */
    {0xFE, 0x02, 0x04, 0x08, 0x10, 0x20, 0x20}, /* 7 */
    {0x7C, 0x82, 0x82, 0x7C, 0x82, 0x82, 0x7C}, /* 8 */
    {0x7C, 0x82, 0x82, 0x7E, 0x02, 0x04, 0x78}  /* 9 */
};

/* =============================================================================
 * Border and Separator Drawing
 * ============================================================================= */

void ui_draw_decorated_border(SDL_Renderer *renderer, SDL_Rect *rect, 
                              SDL_Color color, int edge)
{
    SDL_Rect outline_rect;
    int d, i;

    d = 2 * edge;
    if (!renderer || !rect || rect->w < d + 6 || rect->h < d + 6)
        return;
    
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    
    /* Draw double-line border for polished look */
    for (i = 0; i < 2; i++) {
        outline_rect.x = rect->x + edge + i;
        outline_rect.y = rect->y + edge + i;
        outline_rect.w = rect->w - d - i - i;
        outline_rect.h = rect->h - d - i - i;
        SDL_RenderDrawRect(renderer, &outline_rect);
    }
}

void ui_draw_etched_separator(SDL_Renderer *renderer, int x1, int y, int x2)
{
    /* Draw light line (top) */
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDrawLine(renderer, x1, y, x2, y);
    /* Draw dark line (bottom) for 3D etched effect */
    SDL_SetRenderDrawColor(renderer, 180, 180, 180, 255);
    SDL_RenderDrawLine(renderer, x1, y + 1, x2, y + 1);
}

/* =============================================================================
 * Bitmap Text Rendering
 * ============================================================================= */

void ui_draw_bitmap_text(SDL_Renderer *renderer, const char *text, 
                         int x, int y, SDL_Color color)
{
    if (!text || !renderer) return;
    
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    
    int start_x = x;
    for (int i = 0; text[i] != '\0' && i < 100; i++) {
        char c = text[i];
        int char_x = start_x + i * 7;
        int char_y = y;
        
        if (c >= 'A' && c <= 'Z') {
            int idx = c - 'A';
            for (int row = 0; row < 7; row++) {
                for (int col = 0; col < 5; col++) {
                    if (font_data_alpha[idx][row] & (1 << (4 - col))) {
                        SDL_RenderDrawPoint(renderer, char_x + col, char_y + row);
                    }
                }
            }
        } else if (c >= 'a' && c <= 'z') {
            int idx = c - 'a';
            for (int row = 0; row < 7; row++) {
                for (int col = 0; col < 5; col++) {
                    if (font_data_alpha[idx][row] & (1 << (4 - col))) {
                        SDL_RenderDrawPoint(renderer, char_x + col, char_y + row);
                    }
                }
            }
        } else if (c >= '0' && c <= '9') {
            int idx = c - '0';
            for (int row = 0; row < 7; row++) {
                for (int col = 0; col < 5; col++) {
                    if (font_data_num[idx][row] & (1 << (4 - col))) {
                        SDL_RenderDrawPoint(renderer, char_x + col, char_y + row);
                    }
                }
            }
        } else {
            /* Special characters */
            switch (c) {
            case ':':
                SDL_RenderDrawPoint(renderer, char_x + 2, char_y + 2);
                SDL_RenderDrawPoint(renderer, char_x + 2, char_y + 4);
                break;
            case '/':
                SDL_RenderDrawLine(renderer, char_x + 3, char_y, char_x + 1, char_y + 6);
                break;
            case '.':
                SDL_RenderDrawPoint(renderer, char_x + 2, char_y + 5);
                break;
            case '-':
                SDL_RenderDrawLine(renderer, char_x + 1, char_y + 3, char_x + 4, char_y + 3);
                break;
            case '_':
                SDL_RenderDrawLine(renderer, char_x + 1, char_y + 6, char_x + 4, char_y + 6);
                break;
            case 'x':
                SDL_RenderDrawLine(renderer, char_x + 1, char_y + 1, char_x + 4, char_y + 5);
                SDL_RenderDrawLine(renderer, char_x + 1, char_y + 5, char_x + 4, char_y + 1);
                break;
            case ' ':
                /* Space - do nothing */
                break;
            case '(':
                SDL_RenderDrawLine(renderer, char_x + 3, char_y, char_x + 1, char_y + 3);
                SDL_RenderDrawLine(renderer, char_x + 1, char_y + 3, char_x + 3, char_y + 6);
                break;
            case ')':
                SDL_RenderDrawLine(renderer, char_x + 1, char_y, char_x + 3, char_y + 3);
                SDL_RenderDrawLine(renderer, char_x + 3, char_y + 3, char_x + 1, char_y + 6);
                break;
            case ',':
                SDL_RenderDrawPoint(renderer, char_x + 2, char_y + 5);
                SDL_RenderDrawPoint(renderer, char_x + 1, char_y + 6);
                break;
            default:
                /* Unknown character - draw a placeholder */
                break;
            }
        }
    }
}

/* =============================================================================
 * TTF Text Rendering (when available)
 * ============================================================================= */

#ifdef CONFIG_SDL_TTF
void ui_render_text_with_shadow(SDL_Renderer *renderer, TTF_Font *font,
                                const char *text, int x, int y,
                                SDL_Color text_color, SDL_Color shadow_color)
{
    if (!font || !text) return;
    
    /* Draw shadow first (offset by 1 pixel) */
    SDL_Surface *shadow_surface = TTF_RenderText_Blended(font, text, shadow_color);
    if (shadow_surface) {
        SDL_Texture *shadow_texture = SDL_CreateTextureFromSurface(renderer, shadow_surface);
        if (shadow_texture) {
            SDL_Rect shadow_rect = {x + 1, y + 1, shadow_surface->w, shadow_surface->h};
            SDL_RenderCopy(renderer, shadow_texture, NULL, &shadow_rect);
            SDL_DestroyTexture(shadow_texture);
        }
        SDL_FreeSurface(shadow_surface);
    }
    
    /* Draw main text */
    SDL_Surface *text_surface = TTF_RenderText_Blended(font, text, text_color);
    if (text_surface) {
        SDL_Texture *text_texture = SDL_CreateTextureFromSurface(renderer, text_surface);
        if (text_texture) {
            SDL_Rect text_rect = {x, y, text_surface->w, text_surface->h};
            SDL_RenderCopy(renderer, text_texture, NULL, &text_rect);
            SDL_DestroyTexture(text_texture);
        }
        SDL_FreeSurface(text_surface);
    }
}
#endif

/* =============================================================================
 * Icon Drawing
 * ============================================================================= */

void ui_draw_icon(SDL_Renderer *renderer, const char *icon_name, 
                  int x, int y, int size)
{
    if (!icon_name || !renderer) return;
    
    /* Build the relative path to the icon - relative to binary directory */
    /* Binary is in emulator-v2/bin/, icons are in emulator-v2/tizen/src/ui/resource/icons/ */
    char icon_path[512];
    snprintf(icon_path, sizeof(icon_path), "../tizen/src/ui/resource/icons/%s", icon_name);
    
    /* Try to load the icon using the utility function */
    SDL_Surface *icon_surface = ui_load_image_surface(icon_path);
    
    if (!icon_surface) {
        /* Try alternative path without ../ prefix */
        snprintf(icon_path, sizeof(icon_path), "tizen/src/ui/resource/icons/%s", icon_name);
        icon_surface = ui_load_image_surface(icon_path);
    }
    
    if (icon_surface) {
        SDL_Texture *icon_texture = SDL_CreateTextureFromSurface(renderer, icon_surface);
        if (icon_texture) {
            SDL_Rect dest_rect = {x, y, size, size};
            SDL_RenderCopy(renderer, icon_texture, NULL, &dest_rect);
            SDL_DestroyTexture(icon_texture);
        }
        SDL_FreeSurface(icon_surface);
    }
}

/* =============================================================================
 * Special Symbol Drawing
 * ============================================================================= */

void ui_draw_checkmark(SDL_Renderer *renderer, int x, int y, SDL_Color color)
{
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    
    /* Draw checkmark with thick lines */
    SDL_RenderDrawLine(renderer, x - 6, y, x - 2, y + 6);
    SDL_RenderDrawLine(renderer, x - 2, y + 6, x + 8, y - 6);
    SDL_RenderDrawLine(renderer, x - 5, y + 1, x - 1, y + 6);
    SDL_RenderDrawLine(renderer, x - 1, y + 6, x + 7, y - 5);
}

void ui_draw_submenu_arrow(SDL_Renderer *renderer, int x, int y, SDL_Color color)
{
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    
    /* Draw right-pointing arrow */
    SDL_RenderDrawLine(renderer, x, y - 4, x + 6, y);
    SDL_RenderDrawLine(renderer, x, y + 4, x + 6, y);
    SDL_RenderDrawLine(renderer, x, y - 3, x + 4, y);
    SDL_RenderDrawLine(renderer, x, y + 3, x + 4, y);
}

/* =============================================================================
 * Menu Item Drawing
 * ============================================================================= */

void ui_draw_menu_item(SDL_Renderer *renderer, int index, int y_offset,
                       const char *label, const char *icon,
                       bool is_hovered, bool has_submenu, bool is_checked,
                       int menu_width, int item_height,
                       const UIColorScheme *colors
#ifdef CONFIG_SDL_TTF
                       , TTF_Font *font
#endif
                       )
{
    SDL_Rect item_rect = {2, y_offset, menu_width - 4, item_height};
    
    /* Draw hover highlight */
    if (is_hovered) {
        SDL_SetRenderDrawColor(renderer, colors->hover_bg.r, colors->hover_bg.g, 
                               colors->hover_bg.b, colors->hover_bg.a);
        SDL_RenderFillRect(renderer, &item_rect);
        SDL_SetRenderDrawColor(renderer, colors->hover_border.r, colors->hover_border.g,
                               colors->hover_border.b, colors->hover_border.a);
        SDL_RenderDrawRect(renderer, &item_rect);
    }
    
    /* Draw icon if available */
    if (icon) {
        int icon_size = SUBMENU_ICON_SIZE;
        int icon_x = 8;
        int icon_y = y_offset + (item_height - icon_size) / 2;
        ui_draw_icon(renderer, icon, icon_x, icon_y, icon_size);
    }
    
    /* Draw text */
    int text_x = icon ? 30 : 12;
    int text_y = y_offset + 5;
    
#ifdef CONFIG_SDL_TTF
    if (font) {
        ui_render_text_with_shadow(renderer, font, label, text_x, text_y,
                                   colors->text_color, colors->text_shadow);
    } else
#endif
    {
        /* Draw shadow then main text */
        ui_draw_bitmap_text(renderer, label, text_x + 1, text_y + 1, colors->text_shadow);
        ui_draw_bitmap_text(renderer, label, text_x, text_y, colors->text_color);
    }
    
    /* Draw checkmark if checked */
    if (is_checked) {
        int check_x = menu_width - 20;
        int check_y = y_offset + item_height / 2;
        ui_draw_checkmark(renderer, check_x, check_y, colors->checkmark_color);
    }
    
    /* Draw arrow for items with submenus */
    if (has_submenu) {
        int arrow_x = menu_width - 15;
        int arrow_y = y_offset + item_height / 2;
        ui_draw_submenu_arrow(renderer, arrow_x, arrow_y, colors->arrow_color);
    }
}

/* =============================================================================
 * Window Management Helpers
 * ============================================================================= */

SDL_Window *ui_create_popup_window(SDL_Window *parent, int x, int y, 
                                   int width, int height, bool always_on_top)
{
    SDL_Window *window = SDL_CreateWindow(
        "popup",
        x, y, width, height,
        SDL_WINDOW_BORDERLESS | SDL_WINDOW_SKIP_TASKBAR | SDL_WINDOW_POPUP_MENU | SDL_WINDOW_ALLOW_HIGHDPI
    );
    
    if (window && parent) {
        SDL_SetWindowModalFor(window, parent);
        
        if (always_on_top) {
            SDL_SetWindowAlwaysOnTop(window, SDL_TRUE);
        }
        
        SDL_RaiseWindow(window);
        SDL_SetWindowInputFocus(window);
    }
    
    return window;
}

void ui_set_window_always_on_top(SDL_Window *window, bool enabled)
{
    if (window) {
        SDL_SetWindowAlwaysOnTop(window, enabled ? SDL_TRUE : SDL_FALSE);
        if (enabled) {
            SDL_RaiseWindow(window);
        }
    }
}

/* =============================================================================
 * Mouse Position Helpers
 * ============================================================================= */

bool ui_is_point_in_rect(int x, int y, int rect_x, int rect_y, 
                         int rect_w, int rect_h)
{
    return (x >= rect_x && x < rect_x + rect_w &&
            y >= rect_y && y < rect_y + rect_h);
}

bool ui_is_mouse_in_window(SDL_Window *window, int global_x, int global_y)
{
    if (!window) return false;
    
    int win_x, win_y, win_w, win_h;
    SDL_GetWindowPosition(window, &win_x, &win_y);
    SDL_GetWindowSize(window, &win_w, &win_h);
    
    return ui_is_point_in_rect(global_x, global_y, win_x, win_y, win_w, win_h);
}