/*
 * Tizen QEMU About Window Implementation
 *
 * About dialog shown from Advanced > About in the context menu
 */

#include "qemu/osdep.h"
#include "qemu/module.h"
#include "ui/sdl2.h"
#include "ui_common.h"
#include "about_window.h"
#include "resource/ui_strings.h"
#include "tizen/src/ui/build_info.h"
#include "sysemu/sysemu.h"
#include "emulator.h"

#ifdef CONFIG_SDL_TTF
#include <SDL2/SDL_ttf.h>
#endif

#include "util/new_debug_ch.h"

DECLARE_DEBUG_CHANNEL(ui);


/* =============================================================================
 * Helper: Read SDK version from config file
 * ============================================================================= */

static char *read_sdk_version(void)
{
    /*
     * Find sdk.version relative to the emulator binary.
     * The SDK root is 5 directories up from the binary location
     * (SDK_ROOT_PATH = "../../../../../").
     * The sdk.version file contains: TIZEN_SDK_VERSION=10.0
     */
    /*
     * Try multiple paths to find sdk.version:
     * 1. Relative to the emulator binary: base_path + "../../../../../sdk.version"
     *    (SDK_ROOT_PATH = "../../../../../" — 5 dirs up from the binary)
     * 2. Fallback: absolute path for development/testing
     */
    const char *sdk_version_path = NULL;
    char *rel_path = NULL;
    FILE *fp = NULL;

    /* Attempt 1: Relative path from emulator binary */
    char *base_path = SDL_GetBasePath();
    if (base_path) {
        rel_path = g_build_filename(base_path, SDK_ROOT_PATH, SDK_VERSION_FILE, NULL);
        SDL_free(base_path);
        LOG_TRACE("[About] Trying relative path: %s\n", rel_path);
        fp = fopen(rel_path, "r");
        if (fp) {
            LOG_TRACE("[About] Found sdk.version via relative path: %s\n", rel_path);
        } else {
            LOG_TRACE("[About] Relative path failed, trying fallback\n");
        }
    }

    /* Attempt 2: Absolute fallback path (for development) */
    if (!fp) {
        g_free(rel_path);
        rel_path = NULL;
        sdk_version_path = "/home/reyadath-ullah/tizen-studio/sdk.version";
        LOG_TRACE("[About] Trying fallback path: %s\n", sdk_version_path);
        fp = fopen(sdk_version_path, "r");
    }

    /* Clean up path string */
    g_free(rel_path);


    if (!fp) {
        LOG_SEVERE("[About] Could not open sdk.version file\n");
        return g_strdup(GENERIC_TEXT_UNDEFINED);
    }

    char buf[256] = {0};
    while (fgets(buf, sizeof(buf), fp)) {
        /* Look for TIZEN_SDK_VERSION=<value> */
        if (strncmp(buf, SDK_VERSION_FILE_KEY, strlen(SDK_VERSION_FILE_KEY)) == 0) {
            char *eq = strchr(buf, '=');
            if (eq) {
                eq++; /* skip '=' */
                /* Trim whitespace/newline */
                size_t len = strlen(eq);
                while (len > 0 && (eq[len-1] == '\n' || eq[len-1] == '\r' || 
                                   eq[len-1] == ' ' || eq[len-1] == '\t')) {
                    eq[--len] = '\0';
                }
                fclose(fp);
                LOG_INFO("[About] Found SDK version: %s\n", eq);
                return g_strdup(eq);
            }
        }
    }

    fclose(fp);
    LOG_SEVERE("[About] Key '%s' not found in sdk.version\n", SDK_VERSION_FILE_KEY);
    return g_strdup(GENERIC_TEXT_UNDEFINED);
}

/* =============================================================================
 * Helper: Get platform version for display
 * ============================================================================= */

/* Use get_platform_version() from emul_state.h (takes void) */

/* =============================================================================
 * Window Management
 * ============================================================================= */

void tizen_show_about_window(struct sdl2_console *scon)
{
    if (scon->about_window_visible) return;

    int main_x, main_y, main_w, main_h;
    SDL_GetWindowPosition(scon->real_window, &main_x, &main_y);
    SDL_GetWindowSize(scon->real_window, &main_w, &main_h);

    int win_x = main_x + (main_w - ABOUT_WINDOW_WIDTH) / 2;
    int win_y = main_y + (main_h - ABOUT_WINDOW_HEIGHT) / 2;

    if (!scon->about_window_initialized) {
        scon->about_window = SDL_CreateWindow(
            "About Emulator",
            win_x, win_y,
            ABOUT_WINDOW_WIDTH, ABOUT_WINDOW_HEIGHT,
            SDL_WINDOW_SHOWN | SDL_WINDOW_ALWAYS_ON_TOP | SDL_WINDOW_ALLOW_HIGHDPI
        );

        if (scon->about_window) {
            scon->about_window_renderer = SDL_CreateRenderer(
                scon->about_window, -1, SDL_RENDERER_ACCELERATED
            );
            scon->about_window_initialized = true;
            scon->about_window_close_hovered = false;
        }
    } else {
        SDL_SetWindowPosition(scon->about_window, win_x, win_y);
        SDL_ShowWindow(scon->about_window);
    }

    if (scon->about_window) {
        SDL_RaiseWindow(scon->about_window);
    }

    scon->about_window_visible = true;
    tizen_draw_about_window(scon);
}

void tizen_hide_about_window(struct sdl2_console *scon)
{
    if (scon->about_window_visible) {
        scon->about_window_visible = false;
        scon->about_window_close_hovered = false;
        if (scon->about_window) {
            SDL_HideWindow(scon->about_window);
        }
    }
}

void tizen_destroy_about_window(struct sdl2_console *scon)
{
    tizen_hide_about_window(scon);

    if (scon->about_window_renderer) {
        SDL_DestroyRenderer(scon->about_window_renderer);
        scon->about_window_renderer = NULL;
    }
    if (scon->about_window) {
        SDL_DestroyWindow(scon->about_window);
        scon->about_window = NULL;
    }
    scon->about_window_initialized = false;
}

/* =============================================================================
 * Drawing
 * ============================================================================= */

void tizen_draw_about_window(struct sdl2_console *scon)
{
    if (!scon->about_window_visible || !scon->about_window_renderer) return;

    SDL_Renderer *renderer = scon->about_window_renderer;
    int W = ABOUT_WINDOW_WIDTH;
    int H = ABOUT_WINDOW_HEIGHT;

    /* ---- Colors ---- */
    SDL_Color header_bg       = {29, 62, 104, 255};    /* Dark blue */
    SDL_Color white           = {255, 255, 255, 255};
    SDL_Color content_bg      = {255, 255, 255, 255};
    SDL_Color label_color     = {80, 80, 80, 255};
    SDL_Color value_color     = {33, 33, 33, 255};
    SDL_Color link_color      = {0, 100, 200, 255};
    SDL_Color separator_color = {200, 200, 200, 255};
    SDL_Color btn_border      = {41, 128, 185, 255};   /* Blue */
    SDL_Color btn_hover_bg    = {220, 235, 250, 255};  /* Light blue */
    SDL_Color btn_text_color  = {41, 128, 185, 255};

    /* ---- Clear background ---- */
    SDL_SetRenderDrawColor(renderer, content_bg.r, content_bg.g, content_bg.b, content_bg.a);
    SDL_RenderClear(renderer);

    /* ==== TOP SECTION — Branded Header ==== */
    SDL_Rect header_rect = {0, 0, W, ABOUT_HEADER_HEIGHT};
    SDL_SetRenderDrawColor(renderer, header_bg.r, header_bg.g, header_bg.b, header_bg.a);
    SDL_RenderFillRect(renderer, &header_rect);

    /* Try to load and draw about_bg.png using the utility function */
#ifdef CONFIG_SDL_IMAGE
    {
        /* Try loading from relative path (relative to binary directory) */
        /* Binary is in emulator-v2/bin/, image is in emulator-v2/tizen/src/ui/resource/images/ */
        SDL_Surface *bg_surface = ui_load_image_surface("../tizen/src/ui/resource/images/about_bg.png");
        
        if (!bg_surface) {
            /* Try alternative path */
            bg_surface = ui_load_image_surface("tizen/src/ui/resource/images/about_bg.png");
        }
        
        if (bg_surface) {
            SDL_Texture *bg_texture = SDL_CreateTextureFromSurface(renderer, bg_surface);
            if (bg_texture) {
                SDL_Rect dst = {0, 0, W, ABOUT_HEADER_HEIGHT};
                SDL_RenderCopy(renderer, bg_texture, NULL, &dst);
                SDL_DestroyTexture(bg_texture);
                LOG_TRACE("[About] Background texture rendered successfully\n");
            } else {
                LOG_INFO("[About] Failed to create texture from surface: %s\n", SDL_GetError());
            }
            SDL_FreeSurface(bg_surface);
        } else {
            LOG_INFO("[About] No background image found, using fallback dark blue header\n");
        }
    }
#else
    LOG_INFO("[About] CONFIG_SDL_IMAGE not defined - image loading disabled\n");
#endif

    /* Line 1: "TIZEN STUDIO" */
    int text1_y = 25;
#ifdef CONFIG_SDL_TTF
    if (scon->menu_font) {
        SDL_Surface *surf = TTF_RenderText_Blended(scon->menu_font, "TIZEN STUDIO", white);
        if (surf) {
            SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surf);
            if (tex) {
                SDL_Rect dst = {20, text1_y, surf->w, surf->h};
                SDL_RenderCopy(renderer, tex, NULL, &dst);
                SDL_DestroyTexture(tex);
            }
            SDL_FreeSurface(surf);
        }
    } else
#endif
    {
        ui_draw_bitmap_text(renderer, "TIZEN STUDIO", 20, text1_y, white);
    }

    /* Line 2: "Emulator for [platform version]" */
    int text2_y = 50;
    char platform_text[256];
    snprintf(platform_text, sizeof(platform_text), "Emulator for %s", get_platform_version());

#ifdef CONFIG_SDL_TTF
    if (scon->menu_font) {
        SDL_Surface *surf = TTF_RenderText_Blended(scon->menu_font, platform_text, white);
        if (surf) {
            SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surf);
            if (tex) {
                SDL_Rect dst = {20, text2_y, surf->w, surf->h};
                SDL_RenderCopy(renderer, tex, NULL, &dst);
                SDL_DestroyTexture(tex);
            }
            SDL_FreeSurface(surf);
        }
    } else
#endif
    {
        ui_draw_bitmap_text(renderer, platform_text, 20, text2_y, white);
    }

    /* ==== MIDDLE SECTION — Information Grid ==== */
    int grid_y = ABOUT_HEADER_HEIGHT + 15;
    int row_height = 24;
    int label_x = 25;
    int value_x = 150;

    /* Read dynamic values */
    char *sdk_version = read_sdk_version();
    const char *pkg_version = PKGINFO_VERSION;  /* From build_info.h (generated at build time) */
    const char *build_date = BUILD_DATE;         /* From build_info.h (generated at build time) */

    /* Grid rows — use ui_strings.h constants for labels and URL */
    struct { const char *label; const char *value; bool is_link; } rows[] = {
        {ABOUT_SDK_VERSION_TEXT, sdk_version,       false},
        {ABOUT_PKG_VERSION_TEXT, pkg_version,       false},
        {ABOUT_BUILD_DATE_TEXT,  build_date,        false},
        {ABOUT_VISIT_TEXT,       SDK_OFFICIAL_URL,  true},
    };
    int row_count = sizeof(rows) / sizeof(rows[0]);

    for (int i = 0; i < row_count; i++) {
        int y = grid_y + i * row_height;

        /* Label (bold-ish) */
#ifdef CONFIG_SDL_TTF
        if (scon->menu_font) {
            SDL_Surface *surf = TTF_RenderText_Blended(scon->menu_font, rows[i].label, label_color);
            if (surf) {
                SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surf);
                if (tex) {
                    SDL_Rect dst = {label_x, y, surf->w, surf->h};
                    SDL_RenderCopy(renderer, tex, NULL, &dst);
                    SDL_DestroyTexture(tex);
                }
                SDL_FreeSurface(surf);
            }
        } else
#endif
        {
            ui_draw_bitmap_text(renderer, rows[i].label, label_x, y + 4, label_color);
        }

        /* Value */
        SDL_Color val_color = rows[i].is_link ? link_color : value_color;
#ifdef CONFIG_SDL_TTF
        if (scon->menu_font) {
            SDL_Surface *surf = TTF_RenderText_Blended(scon->menu_font, rows[i].value, val_color);
            if (surf) {
                SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surf);
                if (tex) {
                    SDL_Rect dst = {value_x, y, surf->w, surf->h};
                    SDL_RenderCopy(renderer, tex, NULL, &dst);

                    /* Draw underline for link */
                    if (rows[i].is_link) {
                        SDL_SetRenderDrawColor(renderer, link_color.r, link_color.g, link_color.b, link_color.a);
                        SDL_RenderDrawLine(renderer, value_x, y + surf->h, value_x + surf->w, y + surf->h);
                    }

                    SDL_DestroyTexture(tex);
                }
                SDL_FreeSurface(surf);
            }
        } else
#endif
        {
            ui_draw_bitmap_text(renderer, rows[i].value, value_x, y + 4, val_color);
            if (rows[i].is_link) {
                /* Approximate underline for bitmap text */
                SDL_SetRenderDrawColor(renderer, link_color.r, link_color.g, link_color.b, link_color.a);
                SDL_RenderDrawLine(renderer, value_x, y + 18, value_x + 180, y + 18);
            }
        }
    }

    g_free(sdk_version);

    /* ==== BOTTOM SECTION — Separator + Close Button ==== */

    /* Separator line */
    int sep_y = ABOUT_CLOSE_BTN_Y - 12;
    SDL_SetRenderDrawColor(renderer, separator_color.r, separator_color.g, separator_color.b, separator_color.a);
    SDL_RenderDrawLine(renderer, 15, sep_y, W - 15, sep_y);

    /* Close button */
    int btn_x = W - ABOUT_CLOSE_BTN_WIDTH - 20;
    SDL_Rect btn_rect = {btn_x, ABOUT_CLOSE_BTN_Y, ABOUT_CLOSE_BTN_WIDTH, ABOUT_CLOSE_BTN_HEIGHT};

    if (scon->about_window_close_hovered) {
        SDL_SetRenderDrawColor(renderer, btn_hover_bg.r, btn_hover_bg.g, btn_hover_bg.b, btn_hover_bg.a);
        SDL_RenderFillRect(renderer, &btn_rect);
    }

    SDL_SetRenderDrawColor(renderer, btn_border.r, btn_border.g, btn_border.b, btn_border.a);
    SDL_RenderDrawRect(renderer, &btn_rect);

    /* Button text */
#ifdef CONFIG_SDL_TTF
    if (scon->menu_font) {
        SDL_Surface *surf = TTF_RenderText_Blended(scon->menu_font, "Close", btn_text_color);
        if (surf) {
            SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surf);
            if (tex) {
                int text_x = btn_x + (ABOUT_CLOSE_BTN_WIDTH - surf->w) / 2;
                int text_y = ABOUT_CLOSE_BTN_Y + (ABOUT_CLOSE_BTN_HEIGHT - surf->h) / 2;
                SDL_Rect dst = {text_x, text_y, surf->w, surf->h};
                SDL_RenderCopy(renderer, tex, NULL, &dst);
                SDL_DestroyTexture(tex);
            }
            SDL_FreeSurface(surf);
        }
    } else
#endif
    {
        ui_draw_bitmap_text(renderer, "Close",
                            btn_x + (ABOUT_CLOSE_BTN_WIDTH - 30) / 2,
                            ABOUT_CLOSE_BTN_Y + 8, btn_text_color);
    }

    /* Window border */
    SDL_Rect border = {0, 0, W, H};
    SDL_SetRenderDrawColor(renderer, separator_color.r, separator_color.g, separator_color.b, separator_color.a);
    SDL_RenderDrawRect(renderer, &border);

    SDL_RenderPresent(renderer);
}