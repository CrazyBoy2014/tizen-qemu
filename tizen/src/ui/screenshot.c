/*
 * Tizen QEMU Screenshot Implementation
 *
 * Capture display and show preview dialog with save/copy/refresh/zoom
 */

#include "qemu/osdep.h"
#include "qemu/module.h"
#include "ui/sdl2.h"
#include "screenshot.h"
#include "ui_common.h"
#include "resource/ui_strings.h"
#include "sysemu/sysemu.h"

#ifdef CONFIG_SDL_TTF
#include <SDL2/SDL_ttf.h>
#endif

#ifdef CONFIG_OPENGL
#include <epoxy/gl.h>
#endif

#include <time.h>
#include <sys/stat.h>
#include "tizen/src/emul_state.h"

#include "util/new_debug_ch.h"

DECLARE_DEBUG_CHANNEL(ui);

/* Thread data for non-blocking file dialog */
typedef struct {
    struct sdl2_console *scon;
    SDL_Surface *surface;       /* copy of screenshot surface */
    char *default_path;         /* default save path for dialog */
    char *result_path;          /* path returned by zenity (allocated) */
    bool done;
    SDL_Thread *thread;
} SSFileDialogData;

static int ss_file_dialog_thread(void *data)
{
    SSFileDialogData *fd = (SSFileDialogData *)data;
    
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    const char *filename = fd->default_path;
    /* Extract just the filename portion for the dialog */
    const char *base_name = strrchr(filename, '/');
    base_name = base_name ? base_name + 1 : filename;
    
    char cmd[768];
    snprintf(cmd, sizeof(cmd),
        "zenity --file-selection --save --confirm-overwrite "
        "--filename=%s/%s --title='Save Screenshot' 2>/dev/null",
        home, base_name);
    
    FILE *fp = popen(cmd, "r");
    if (fp) {
        char filepath[512] = {0};
        if (fgets(filepath, sizeof(filepath), fp)) {
            size_t len = strlen(filepath);
            if (len > 0 && filepath[len-1] == '\n') filepath[len-1] = '\0';
            if (len > 1) {
                fd->result_path = g_strdup(filepath);
            }
        }
        pclose(fp);
    }
    
    fd->done = true;
    return 0;
}

/* Icon file paths for toolbar buttons: normal, hover (mv), selected (pressed) */
#define SS_ICON_DIR "../tizen/src/ui/resource/icons"

typedef struct {
    const char *nor_path;
    const char *mv_path;   /* hover */
    const char *sel_path;  /* pressed */
    SDL_Texture *nor_tex;
    SDL_Texture *mv_tex;
    SDL_Texture *sel_tex;
} SSBtnIcons;

static SSBtnIcons ss_btn_icons[3] = {
    { SS_ICON_DIR "/ss_save_nor.png",    SS_ICON_DIR "/ss_save_mv.png",    SS_ICON_DIR "/ss_save_sel.png",    NULL, NULL, NULL },
    { SS_ICON_DIR "/ss_copy_nor.png",    SS_ICON_DIR "/ss_copy_mv.png",    SS_ICON_DIR "/ss_copy_sel.png",    NULL, NULL, NULL },
    { SS_ICON_DIR "/ss_refresh_nor.png", SS_ICON_DIR "/ss_refresh_mv.png", SS_ICON_DIR "/ss_refresh_sel.png", NULL, NULL, NULL },
};

static bool ss_icons_loaded = false;

static void ss_load_icons(SDL_Renderer *renderer)
{
    if (ss_icons_loaded) return;
    
#ifdef CONFIG_SDL_IMAGE
    for (int i = 0; i < 3; i++) {
        /* Try primary path first, then alternative path */
        const char *paths[] = { ss_btn_icons[i].nor_path, ss_btn_icons[i].mv_path, ss_btn_icons[i].sel_path };
        SDL_Texture **texes[] = { &ss_btn_icons[i].nor_tex, &ss_btn_icons[i].mv_tex, &ss_btn_icons[i].sel_tex };
        
        for (int j = 0; j < 3; j++) {
            /* Try primary path */
            SDL_Surface *surf = IMG_Load(paths[j]);
            if (!surf) {
                /* Try alternative path with ../ prefix */
                char alt_path[512];
                snprintf(alt_path, sizeof(alt_path), "../%s", paths[j]);
                surf = IMG_Load(alt_path);
            }
            if (surf) {
                *texes[j] = SDL_CreateTextureFromSurface(renderer, surf);
                SDL_FreeSurface(surf);
            } else {
                LOG_WARNING("[Screenshot] WARNING: Failed to load icon %s: %s\n", paths[j], IMG_GetError());
            }
        }
    }
#else
    LOG_INFO("[Screenshot] INFO: SDL_image not available, using fallback buttons\n");
#endif
    ss_icons_loaded = true;
}

static void ss_cleanup_icons(void)
{
    for (int i = 0; i < 3; i++) {
        if (ss_btn_icons[i].nor_tex) { SDL_DestroyTexture(ss_btn_icons[i].nor_tex); ss_btn_icons[i].nor_tex = NULL; }
        if (ss_btn_icons[i].mv_tex)  { SDL_DestroyTexture(ss_btn_icons[i].mv_tex);  ss_btn_icons[i].mv_tex = NULL; }
        if (ss_btn_icons[i].sel_tex) { SDL_DestroyTexture(ss_btn_icons[i].sel_tex); ss_btn_icons[i].sel_tex = NULL; }
    }
    ss_icons_loaded = false;
}

/* Button X positions in toolbar */
static const int ss_btn_x_positions[3] = {10, 44, 78};

/* Zoom percentages indexed by zoom level */
static const int zoom_percents[SCREENSHOT_ZOOM_LEVELS] = {25, 50, 75, 100, 200, 300, 400};

int tizen_screenshot_zoom_percent(int zoom_level)
{
    if (zoom_level < 0 || zoom_level >= SCREENSHOT_ZOOM_LEVELS) return 100;
    return zoom_percents[zoom_level];
}

/* =============================================================================
 * Display Capture
 * ============================================================================= */

SDL_Surface *tizen_capture_display(struct sdl2_console *scon)
{
    if (!scon->real_window) {
        LOG_SEVERE("[Screenshot] ERROR: No real_window\n");
        return NULL;
    }

    int width, height;
    SDL_GetWindowSize(scon->real_window, &width, &height);

    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32,
                                                           SDL_PIXELFORMAT_RGBA32);
    if (!surface) {
        LOG_SEVERE("[Screenshot] ERROR: Failed to create surface: %s\n", SDL_GetError());
        return NULL;
    }

#ifdef CONFIG_OPENGL
    if (scon->opengl) {
        /* Capture from OpenGL framebuffer */
        SDL_GL_MakeCurrent(scon->real_window, scon->winctx);
        
        /* Read pixels directly into the surface.
         * QEMU's GL renderer already renders with Y-flipped coordinates,
         * so the default framebuffer content matches screen orientation.
         * glReadPixels reads bottom-to-top by default, but since QEMU
         * flips the texture when rendering, the result is already correct. */
        glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, surface->pixels);
        
        LOG_INFO("[Screenshot] Captured %dx%d from OpenGL\n", width, height);
        return surface;
    }
#endif

    /* Non-OpenGL path: use SDL_RenderReadPixels */
    if (scon->real_renderer) {
        SDL_Rect rect = {0, 0, width, height};
        if (SDL_RenderReadPixels(scon->real_renderer, &rect, SDL_PIXELFORMAT_RGBA32,
                                  surface->pixels, surface->pitch) != 0) {
            LOG_SEVERE("[Screenshot] ERROR: RenderReadPixels failed: %s\n", SDL_GetError());
            SDL_FreeSurface(surface);
            return NULL;
        }
        LOG_INFO("[Screenshot] Captured %dx%d from SDL renderer\n", width, height);
        return surface;
    }

    LOG_SEVERE("[Screenshot] ERROR: No capture method available\n");
    SDL_FreeSurface(surface);
    return NULL;
}

/* =============================================================================
 * Save Screenshot
 * ============================================================================= */

int tizen_save_screenshot(SDL_Surface *surface, const char *filepath)
{
    if (!surface || !filepath) return -1;
    
#ifdef CONFIG_SDL_IMAGE
    if (IMG_SavePNG(surface, filepath) == 0) {
        LOG_INFO("[Screenshot] Saved PNG: %s\n", filepath);
        return 0;
    }
    LOG_SEVERE("[Screenshot] IMG_SavePNG failed: %s, trying BMP\n", IMG_GetError());
#endif
    
    /* Fallback: save as BMP (always available in SDL2) */
    if (SDL_SaveBMP(surface, filepath) == 0) {
        LOG_INFO("[Screenshot] Saved BMP: %s\n", filepath);
        return 0;
    }
    
    LOG_SEVERE("[Screenshot] ERROR: Failed to save: %s\n", SDL_GetError());
    return -1;
}

/* Generate default save path: ~/VM_name-timestamp.png */
char *generate_screenshot_path(struct sdl2_console *scon)
{
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    
    const char *vm = get_vm_name();
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    char timestamp[64];
    strftime(timestamp, sizeof(timestamp), "%Y%m%d_%H%M%S", tm_info);
    
    char *path;
#ifdef CONFIG_SDL_IMAGE
    path = g_strdup_printf("%s/%s-%s.png", home, vm, timestamp);
#else
    path = g_strdup_printf("%s/%s-%s.bmp", home, vm, timestamp);
#endif
    return path;
}

/* =============================================================================
 * Dialog Show/Hide/Destroy
 * ============================================================================= */

void tizen_show_screenshot_dialog(struct sdl2_console *scon)
{
    LOG_TRACE("[Screenshot] Showing dialog...\n");
    
    if (!scon->real_window) return;
    
    if (scon->screenshot_visible) {
        tizen_hide_screenshot_dialog(scon);
    }
    
    /* Capture the display first */
    SDL_Surface *capture = tizen_capture_display(scon);
    if (!capture) {
        LOG_WARNING("[Screenshot] Capture failed, showing blank\n");
    }
    
    /* Free previous capture */
    if (scon->screenshot_surface) {
        SDL_FreeSurface(scon->screenshot_surface);
        scon->screenshot_surface = NULL;
    }
    if (scon->screenshot_texture) {
        SDL_DestroyTexture(scon->screenshot_texture);
        scon->screenshot_texture = NULL;
    }
    
    scon->screenshot_surface = capture;
    scon->screenshot_zoom_level = SCREENSHOT_ZOOM_DEFAULT;
    scon->screenshot_scroll_x = 0;
    scon->screenshot_scroll_y = 0;
    
    /* Center dialog relative to main window */
    int main_x, main_y, main_w, main_h;
    SDL_GetWindowPosition(scon->real_window, &main_x, &main_y);
    SDL_GetWindowSize(scon->real_window, &main_w, &main_h);
    
    int dialog_x = main_x + (main_w - SCREENSHOT_DIALOG_WIDTH) / 2;
    int dialog_y = main_y + (main_h - SCREENSHOT_DIALOG_HEIGHT) / 2;
    
    if (!scon->screenshot_initialized) {
        scon->screenshot_window = SDL_CreateWindow(
            "Screenshot - Tizen Emulator",
            dialog_x, dialog_y,
            SCREENSHOT_DIALOG_WIDTH, SCREENSHOT_DIALOG_HEIGHT,
            SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_RESIZABLE
        );
        
        if (!scon->screenshot_window) {
            LOG_SEVERE("[Screenshot] ERROR: Failed to create window: %s\n", SDL_GetError());
            return;
        }
        
        scon->screenshot_renderer = SDL_CreateRenderer(scon->screenshot_window, -1,
                                                        SDL_RENDERER_ACCELERATED);
        if (!scon->screenshot_renderer) {
            LOG_SEVERE("[Screenshot] ERROR: Failed to create renderer: %s\n", SDL_GetError());
            SDL_DestroyWindow(scon->screenshot_window);
            scon->screenshot_window = NULL;
            return;
        }
        
        scon->screenshot_initialized = true;
        if (scon->always_on_top) {
            SDL_SetWindowAlwaysOnTop(scon->screenshot_window, SDL_TRUE);
        }
    } else {
        SDL_SetWindowPosition(scon->screenshot_window, dialog_x, dialog_y);
        if (scon->always_on_top) {
            SDL_SetWindowAlwaysOnTop(scon->screenshot_window, SDL_TRUE);
        }
        SDL_ShowWindow(scon->screenshot_window);
    }
    
    SDL_RaiseWindow(scon->screenshot_window);
    scon->screenshot_hovered_btn = SCREENSHOT_BTN_NONE;
    scon->screenshot_visible = true;
    
    tizen_draw_screenshot_dialog(scon);
}

void tizen_hide_screenshot_dialog(struct sdl2_console *scon)
{
    if (scon->screenshot_visible) {
        scon->screenshot_visible = false;
        scon->screenshot_hovered_btn = SCREENSHOT_BTN_NONE;
        
        /* Destroy the window entirely to avoid Z-order interference
         * with context menu submenus. The window will be recreated on next show. */
        if (scon->screenshot_texture) {
            SDL_DestroyTexture(scon->screenshot_texture);
            scon->screenshot_texture = NULL;
        }
        /* Clean up icon textures BEFORE destroying their parent renderer */
        ss_cleanup_icons();
        if (scon->screenshot_renderer) {
            SDL_DestroyRenderer(scon->screenshot_renderer);
            scon->screenshot_renderer = NULL;
        }
        if (scon->screenshot_window) {
            SDL_DestroyWindow(scon->screenshot_window);
            scon->screenshot_window = NULL;
        }
        scon->screenshot_initialized = false;
    }
}

void tizen_destroy_screenshot_dialog(struct sdl2_console *scon)
{
    tizen_hide_screenshot_dialog(scon);
    
    if (scon->screenshot_surface) {
        SDL_FreeSurface(scon->screenshot_surface);
        scon->screenshot_surface = NULL;
    }
    if (scon->screenshot_renderer) {
        SDL_DestroyRenderer(scon->screenshot_renderer);
        scon->screenshot_renderer = NULL;
    }
    if (scon->screenshot_window) {
        SDL_DestroyWindow(scon->screenshot_window);
        scon->screenshot_window = NULL;
    }
    scon->screenshot_initialized = false;
}

/* =============================================================================
 * Dialog Drawing
 * ============================================================================= */

void tizen_draw_screenshot_dialog(struct sdl2_console *scon)
{
    if (!scon->screenshot_visible || !scon->screenshot_renderer) return;
    
    SDL_Renderer *renderer = scon->screenshot_renderer;
    /* Use actual window size to support resizing */
    int W, H;
    SDL_GetWindowSize(scon->screenshot_window, &W, &H);
    
    /* Colors */
    SDL_Color bg = {240, 240, 240, 255};
    SDL_Color toolbar_bg = {220, 220, 220, 255};
    SDL_Color statusbar_bg = {220, 220, 220, 255};
    SDL_Color btn_border = {160, 160, 160, 255};
    SDL_Color text_color = {0, 0, 0, 255};
    SDL_Color view_bg = {48, 48, 48, 255};
    
    /* Clear */
    SDL_SetRenderDrawColor(renderer, bg.r, bg.g, bg.b, bg.a);
    SDL_RenderClear(renderer);
    
    /* Toolbar area (starts at top — OS provides title bar) */
    int toolbar_y = 0;
    SDL_Rect toolbar_rect = {0, toolbar_y, W, SCREENSHOT_TOOLBAR_HEIGHT};
    SDL_SetRenderDrawColor(renderer, toolbar_bg.r, toolbar_bg.g, toolbar_bg.b, toolbar_bg.a);
    SDL_RenderFillRect(renderer, &toolbar_rect);
    
    /* Load icon textures on first draw */
    ss_load_icons(renderer);
    
    /* Toolbar buttons: Save, Copy, Refresh (icon-based) */
    for (int i = 0; i < 3; i++) {
        int bx = ss_btn_x_positions[i];
        int by = toolbar_y + SCREENSHOT_BTN_Y;
        
        bool hovered = (scon->screenshot_hovered_btn == i);
        SDL_Texture *tex = NULL;
        
        if (hovered && ss_btn_icons[i].mv_tex) {
            tex = ss_btn_icons[i].mv_tex;
        } else {
            tex = ss_btn_icons[i].nor_tex;
        }
        
        if (tex) {
            SDL_Rect dst = {bx, by, SCREENSHOT_BTN_ICON_SIZE, SCREENSHOT_BTN_ICON_SIZE};
            SDL_RenderCopy(renderer, tex, NULL, &dst);
        } else {
            /* Fallback: draw a simple bordered rect with text label */
            SDL_Rect btn_rect = {bx, by, SCREENSHOT_BTN_WIDTH, SCREENSHOT_BTN_HEIGHT};
            SDL_SetRenderDrawColor(renderer, btn_border.r, btn_border.g, btn_border.b, btn_border.a);
            SDL_RenderDrawRect(renderer, &btn_rect);
            const char *fallback_labels[] = {"S", "C", "R"};
            ui_draw_bitmap_text(renderer, fallback_labels[i], bx + 8, by + 6, text_color);
        }
    }
    
    /* Zoom slider area - clean smooth slider */
    int slider_x = 120;
    int slider_y = toolbar_y + SCREENSHOT_BTN_Y + SCREENSHOT_BTN_HEIGHT / 2;
    int slider_w = 200;
    
    /* Slider track (rounded appearance) */
    SDL_SetRenderDrawColor(renderer, 180, 180, 180, 255);
    SDL_RenderDrawLine(renderer, slider_x, slider_y, slider_x + slider_w, slider_y);
    
    /* Slider handle */
    int handle_x = slider_x + (scon->screenshot_zoom_level * slider_w) / (SCREENSHOT_ZOOM_LEVELS - 1);
    SDL_SetRenderDrawColor(renderer, 60, 120, 216, 255);
    for (int dy = -7; dy <= 7; dy++) {
        for (int dx = -7; dx <= 7; dx++) {
            if (dx*dx + dy*dy <= 49) {
                SDL_RenderDrawPoint(renderer, handle_x + dx, slider_y + dy);
            }
        }
    }
    /* White dot in center */
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    for (int dy = -3; dy <= 3; dy++) {
        for (int dx = -3; dx <= 3; dx++) {
            if (dx*dx + dy*dy <= 9) {
                SDL_RenderDrawPoint(renderer, handle_x + dx, slider_y + dy);
            }
        }
    }
    
    
    /* View area (image preview) */
    int view_y = toolbar_y + SCREENSHOT_TOOLBAR_HEIGHT;
    int view_h = H - view_y - SCREENSHOT_STATUSBAR_HEIGHT;
    SDL_Rect view_rect = {0, view_y, W, view_h};
    SDL_SetRenderDrawColor(renderer, view_bg.r, view_bg.g, view_bg.b, view_bg.a);
    SDL_RenderFillRect(renderer, &view_rect);
    
    /* Draw captured image */
    if (scon->screenshot_surface) {
        /* Create texture from surface if needed */
        if (!scon->screenshot_texture) {
            scon->screenshot_texture = SDL_CreateTextureFromSurface(renderer, scon->screenshot_surface);
        }
        
        if (scon->screenshot_texture) {
            int zoom = zoom_percents[scon->screenshot_zoom_level];
            float scale = zoom / 100.0f;
            int img_w = scon->screenshot_surface->w;
            int img_h = scon->screenshot_surface->h;
            int disp_w = (int)(img_w * scale);
            int disp_h = (int)(img_h * scale);
            
            /* Center the image in the view area, applying scroll offset */
            int draw_x = (W - disp_w) / 2 + scon->screenshot_scroll_x;
            int draw_y = view_y + (view_h - disp_h) / 2 + scon->screenshot_scroll_y;
            
            SDL_Rect dst_rect = {draw_x, draw_y, disp_w, disp_h};
            
            /* Clip to view area */
            SDL_RenderSetClipRect(renderer, &view_rect);
            SDL_RenderCopy(renderer, scon->screenshot_texture, NULL, &dst_rect);
            SDL_RenderSetClipRect(renderer, NULL);
        }
    } else {
        /* No capture available - show message */
        const char *no_img = "No screenshot available";
        SDL_Color no_img_color = {180, 180, 180, 255};
#ifdef CONFIG_SDL_TTF
        if (scon->menu_font) {
            SDL_Surface *surf = TTF_RenderText_Blended(scon->menu_font, no_img, no_img_color);
            if (surf) {
                SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surf);
                if (tex) {
                    SDL_Rect dst = {W/2 - surf->w/2, view_y + view_h/2 - surf->h/2, surf->w, surf->h};
                    SDL_RenderCopy(renderer, tex, NULL, &dst);
                    SDL_DestroyTexture(tex);
                }
                SDL_FreeSurface(surf);
            }
        } else
#endif
        {
            ui_draw_bitmap_text(renderer, no_img, W/2 - 60, view_y + view_h/2, no_img_color);
        }
    }
    
    /* Status bar */
    int status_y = H - SCREENSHOT_STATUSBAR_HEIGHT;
    SDL_Rect status_rect = {0, status_y, W, SCREENSHOT_STATUSBAR_HEIGHT};
    SDL_SetRenderDrawColor(renderer, statusbar_bg.r, statusbar_bg.g, statusbar_bg.b, statusbar_bg.a);
    SDL_RenderFillRect(renderer, &status_rect);
    
    /* Status text: image dimensions and zoom */
    char status_text[128];
    if (scon->screenshot_surface) {
        snprintf(status_text, sizeof(status_text), "%dx%d (%d%%)",
                 scon->screenshot_surface->w, scon->screenshot_surface->h,
                 zoom_percents[scon->screenshot_zoom_level]);
    } else {
        snprintf(status_text, sizeof(status_text), "Capture failed");
    }
    
    SDL_Color status_color = {100, 100, 100, 255};
#ifdef CONFIG_SDL_TTF
    if (scon->menu_font) {
        SDL_Surface *surf = TTF_RenderText_Blended(scon->menu_font, status_text, status_color);
        if (surf) {
            SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surf);
            if (tex) {
                SDL_Rect dst = {10, status_y + 4, surf->w, surf->h};
                SDL_RenderCopy(renderer, tex, NULL, &dst);
                SDL_DestroyTexture(tex);
            }
            SDL_FreeSurface(surf);
        }
    } else
#endif
    {
        ui_draw_bitmap_text(renderer, status_text, 10, status_y + 4, status_color);
    }
    
    SDL_RenderPresent(renderer);
}

/* =============================================================================
 * Event Handling
 * ============================================================================= */

static bool ss_panning = false;
static int ss_pan_start_x = 0, ss_pan_start_y = 0;
static int ss_pan_scroll_start_x = 0, ss_pan_scroll_start_y = 0;
static bool ss_slider_dragging = false;
static Uint32 ss_prev_mouse_state = 0;

/* Non-blocking file dialog state */
static SSFileDialogData *ss_active_dialog = NULL;

bool tizen_handle_screenshot_events(struct sdl2_console *scon)
{
    if (!scon->screenshot_visible || !scon->screenshot_window) {
        return false;
    }
    
    /* Handle keyboard shortcuts for screenshot dialog */
    SDL_Event key_ev;
    while (SDL_PollEvent(&key_ev)) {
        if (key_ev.type == SDL_KEYDOWN && !key_ev.key.repeat) {
            SDL_Keymod mod = SDL_GetModState();
            
            /* Ctrl+S: Save screenshot */
            if ((mod & KMOD_CTRL) && key_ev.key.keysym.sym == SDLK_s) {
                LOG_TRACE("[Screenshot] Save shortcut (Ctrl+S)\n");
                if (!ss_active_dialog && scon->screenshot_surface) {
                    /* Generate default filename and save directly */
                    const char *vm = get_vm_name();
                    time_t now = time(NULL);
                    struct tm *tm_info = localtime(&now);
                    char timestamp[64];
                    strftime(timestamp, sizeof(timestamp), "%Y%m%d_%H%M%S", tm_info);
                    char default_path[512];
#ifdef CONFIG_SDL_IMAGE
                    snprintf(default_path, sizeof(default_path), "%s/%s-%s.png",
                             getenv("HOME") ? getenv("HOME") : "/tmp", vm, timestamp);
#else
                    snprintf(default_path, sizeof(default_path), "%s/%s-%s.bmp",
                             getenv("HOME") ? getenv("HOME") : "/tmp", vm, timestamp);
#endif
                    tizen_save_screenshot(scon->screenshot_surface, default_path);
                    LOG_TRACE("[Screenshot] Saved to %s\n", default_path);
                }
                continue;
            }
            
            /* Ctrl+C: Copy to clipboard */
            if ((mod & KMOD_CTRL) && key_ev.key.keysym.sym == SDLK_c) {
                LOG_TRACE("[Screenshot] Copy shortcut (Ctrl+C)\n");
                if (scon->screenshot_surface) {
                    const char *tmpdir = getenv("TMPDIR");
                    if (!tmpdir) tmpdir = "/tmp";
                    char tmp_path[256];
                    snprintf(tmp_path, sizeof(tmp_path), "%s/tizen_ss_clipboard_XXXXXX", tmpdir);
                    int fd = mkstemp(tmp_path);
                    if (fd >= 0) {
                        close(fd);
#ifdef CONFIG_SDL_IMAGE
                        char png_path[260];
                        snprintf(png_path, sizeof(png_path), "%s.png", tmp_path);
                        if (IMG_SavePNG(scon->screenshot_surface, png_path) == 0) {
                            char cmd[512];
                            snprintf(cmd, sizeof(cmd),
                                "xclip -selection clipboard -t image/png -i %s 2>/dev/null", png_path);
                            int ret = system(cmd);
                            if (ret == 0) {
                                LOG_TRACE("[Screenshot] Image copied to clipboard\n");
                            }
                            unlink(png_path);
                        }
#else
                        if (SDL_SaveBMP(scon->screenshot_surface, tmp_path) == 0) {
                            LOG_TRACE("[Screenshot] Saved BMP to temp\n");
                        }
#endif
                        unlink(tmp_path);
                    }
                }
                continue;
            }
            
            /* F5: Refresh screenshot */
            if (key_ev.key.keysym.sym == SDLK_F5) {
                LOG_TRACE("[Screenshot] Refresh shortcut (F5)\n");
                /* Capture new screenshot */
                if (scon->screenshot_surface) {
                    SDL_FreeSurface(scon->screenshot_surface);
                }
                if (scon->screenshot_texture) {
                    SDL_DestroyTexture(scon->screenshot_texture);
                    scon->screenshot_texture = NULL;
                }
                scon->screenshot_surface = tizen_capture_display(scon);
                scon->screenshot_scroll_x = 0;
                scon->screenshot_scroll_y = 0;
                tizen_draw_screenshot_dialog(scon);
                continue;
            }
        }
        
        /* Push back unhandled events */
        SDL_PushEvent(&key_ev);
        break;
    }
    
    /* Check if file dialog thread completed */
    if (ss_active_dialog) {
        if (ss_active_dialog->done) {
            SDL_WaitThread(ss_active_dialog->thread, NULL);
            if (ss_active_dialog->result_path && ss_active_dialog->surface) {
                tizen_save_screenshot(ss_active_dialog->surface, ss_active_dialog->result_path);
                g_free(ss_active_dialog->result_path);
            }
            SDL_FreeSurface(ss_active_dialog->surface);
            g_free(ss_active_dialog->default_path);
            g_free(ss_active_dialog);
            ss_active_dialog = NULL;
        } else {
            /* Dialog still open, keep event loop alive but don't process UI clicks */
            return true;
        }
    }
    
    int global_mouse_x, global_mouse_y;
    Uint32 mouse_state = SDL_GetGlobalMouseState(&global_mouse_x, &global_mouse_y);
    bool ss_mouse_clicked = (ss_prev_mouse_state == 0 && (mouse_state & SDL_BUTTON_LMASK));
    ss_prev_mouse_state = mouse_state;
    
    int win_x, win_y, win_w, win_h;
    SDL_GetWindowPosition(scon->screenshot_window, &win_x, &win_y);
    SDL_GetWindowSize(scon->screenshot_window, &win_w, &win_h);
    int local_x = global_mouse_x - win_x;
    int local_y = global_mouse_y - win_y;
    
    int toolbar_y = 0;
    int view_y_start = toolbar_y + SCREENSHOT_TOOLBAR_HEIGHT;
    int view_y_end = win_h - SCREENSHOT_STATUSBAR_HEIGHT;
    
    bool in_dialog = (local_x >= 0 && local_x < win_w &&
                      local_y >= 0 && local_y < win_h);
    bool in_view_area = (local_x >= 0 && local_x < win_w &&
                         local_y >= view_y_start && local_y < view_y_end);
    
    if (ss_panning) {
        if (mouse_state & SDL_BUTTON_LMASK) {
            scon->screenshot_scroll_x = ss_pan_scroll_start_x + (global_mouse_x - ss_pan_start_x);
            scon->screenshot_scroll_y = ss_pan_scroll_start_y + (global_mouse_y - ss_pan_start_y);
            tizen_draw_screenshot_dialog(scon);
        } else {
            ss_panning = false;
        }
        return true;
    }
    
    if (in_dialog) {
        /* Allow panning when image overflows the view area (even at 100% if window is small) */
        bool image_overflows = false;
        if (scon->screenshot_surface) {
            int zoom = zoom_percents[scon->screenshot_zoom_level];
            float scale = zoom / 100.0f;
            int disp_w = (int)(scon->screenshot_surface->w * scale);
            int disp_h = (int)(scon->screenshot_surface->h * scale);
            int view_h = view_y_end - view_y_start;
            image_overflows = (disp_w > win_w || disp_h > view_h);
        }
        
        if (ss_mouse_clicked && in_view_area && image_overflows) {
            ss_panning = true;
            ss_pan_start_x = global_mouse_x;
            ss_pan_start_y = global_mouse_y;
            ss_pan_scroll_start_x = scon->screenshot_scroll_x;
            ss_pan_scroll_start_y = scon->screenshot_scroll_y;
            return true;
        }
        
        int btn_y = toolbar_y + SCREENSHOT_BTN_Y;
        int new_hover = SCREENSHOT_BTN_NONE;
        
        for (int i = 0; i < 3; i++) {
            int bx = ss_btn_x_positions[i];
            if (local_x >= bx && local_x < bx + SCREENSHOT_BTN_WIDTH &&
                local_y >= btn_y && local_y < btn_y + SCREENSHOT_BTN_HEIGHT) {
                new_hover = i;
                if (ss_mouse_clicked) {
                    switch (i) {
                    case SCREENSHOT_BTN_SAVE: {
                        LOG_TRACE("[Screenshot] Save button pressed (non-blocking)\n");
                        if (ss_active_dialog) {
                            LOG_TRACE("[Screenshot] Save dialog already active\n");
                            break;
                        }
                        /* Generate default filename */
                        const char *vm = get_vm_name();
                        time_t now = time(NULL);
                        struct tm *tm_info = localtime(&now);
                        char timestamp[64];
                        strftime(timestamp, sizeof(timestamp), "%Y%m%d_%H%M%S", tm_info);
                        char default_path[512];
#ifdef CONFIG_SDL_IMAGE
                        snprintf(default_path, sizeof(default_path), "%s/%s-%s.png",
                                 getenv("HOME") ? getenv("HOME") : "/tmp", vm, timestamp);
#else
                        snprintf(default_path, sizeof(default_path), "%s/%s-%s.bmp",
                                 getenv("HOME") ? getenv("HOME") : "/tmp", vm, timestamp);
#endif
                        /* Create dialog data with a copy of the surface */
                        SSFileDialogData *fd = g_new0(SSFileDialogData, 1);
                        fd->scon = scon;
                        fd->surface = SDL_ConvertSurface(scon->screenshot_surface,
                                                         scon->screenshot_surface->format, 0);
                        fd->default_path = g_strdup(default_path);
                        fd->result_path = NULL;
                        fd->done = false;
                        
                        /* Launch zenity in background thread */
                        fd->thread = SDL_CreateThread(ss_file_dialog_thread, "ss_save", fd);
                        if (fd->thread) {
                            ss_active_dialog = fd;
                            LOG_TRACE("[Screenshot] File dialog thread started\n");
                        } else {
                            LOG_TRACE("[Screenshot] Thread failed, saving to default path\n");
                            tizen_save_screenshot(fd->surface, fd->default_path);
                            SDL_FreeSurface(fd->surface);
                            g_free(fd->default_path);
                            g_free(fd);
                        }
                        break;
                    }
                    case SCREENSHOT_BTN_COPY: {
                        LOG_TRACE("[Screenshot] Copy to clipboard\n");
                        if (scon->screenshot_surface) {
                            /* Save to temp PNG, then use xclip to copy to clipboard */
                            const char *tmpdir = getenv("TMPDIR");
                            if (!tmpdir) tmpdir = "/tmp";
                            char tmp_path[256];
                            snprintf(tmp_path, sizeof(tmp_path), "%s/tizen_ss_clipboard_XXXXXX", tmpdir);
                            int fd = mkstemp(tmp_path);
                            if (fd >= 0) {
                                close(fd);
#ifdef CONFIG_SDL_IMAGE
                                /* Append .png extension */
                                char png_path[260];
                                snprintf(png_path, sizeof(png_path), "%s.png", tmp_path);
                                if (IMG_SavePNG(scon->screenshot_surface, png_path) == 0) {
                                    char cmd[512];
                                    snprintf(cmd, sizeof(cmd),
                                        "xclip -selection clipboard -t image/png -i %s 2>/dev/null", png_path);
                                    int ret = system(cmd);
                                    if (ret == 0) {
                                        LOG_TRACE("[Screenshot] Image copied to clipboard\n");
                                    } else {
                                        LOG_TRACE("[Screenshot] xclip failed, trying xdg-copy\n");
                                        snprintf(cmd, sizeof(cmd),
                                            "xdg-copy %s 2>/dev/null", png_path);
                                        ret = system(cmd);
                                        (void)ret;
                                    }
                                    unlink(png_path);
                                }
#else
                                if (SDL_SaveBMP(scon->screenshot_surface, tmp_path) == 0) {
                                    LOG_WARNING("[Screenshot] Saved BMP to temp (no PNG clipboard support)\n");
                                }
#endif
                                unlink(tmp_path);
                            }
                        }
                        break;
                    }
                    case SCREENSHOT_BTN_REFRESH:
                        LOG_TRACE("[Screenshot] Refresh - re-capturing\n");
                        if (scon->screenshot_surface) {
                            SDL_FreeSurface(scon->screenshot_surface);
                            scon->screenshot_surface = NULL;
                        }
                        if (scon->screenshot_texture) {
                            SDL_DestroyTexture(scon->screenshot_texture);
                            scon->screenshot_texture = NULL;
                        }
                        scon->screenshot_surface = tizen_capture_display(scon);
                        scon->screenshot_scroll_x = 0;
                        scon->screenshot_scroll_y = 0;
                        tizen_draw_screenshot_dialog(scon);
                        break;
                    }
                }
                break;
            }
        }
        
        int slider_x = 120;
        int slider_w = 200;
        bool in_slider_area = (local_y >= toolbar_y && local_y < toolbar_y + SCREENSHOT_TOOLBAR_HEIGHT &&
                               local_x >= slider_x - 10 && local_x <= slider_x + slider_w + 10);
        
        if (ss_slider_dragging) {
            if (mouse_state & SDL_BUTTON_LMASK) {
                int click_pos = local_x - slider_x;
                if (click_pos < 0) click_pos = 0;
                if (click_pos > slider_w) click_pos = slider_w;
                int new_zoom = (click_pos * (SCREENSHOT_ZOOM_LEVELS - 1) + slider_w / 2) / slider_w;
                if (new_zoom >= SCREENSHOT_ZOOM_LEVELS) new_zoom = SCREENSHOT_ZOOM_LEVELS - 1;
                if (new_zoom != scon->screenshot_zoom_level) {
                    scon->screenshot_zoom_level = new_zoom;
                    scon->screenshot_scroll_x = 0;
                    scon->screenshot_scroll_y = 0;
                    tizen_draw_screenshot_dialog(scon);
                }
            } else {
                ss_slider_dragging = false;
            }
        } else if (ss_mouse_clicked && in_slider_area) {
            ss_slider_dragging = true;
            int click_pos = local_x - slider_x;
            if (click_pos < 0) click_pos = 0;
            if (click_pos > slider_w) click_pos = slider_w;
            int new_zoom = (click_pos * (SCREENSHOT_ZOOM_LEVELS - 1) + slider_w / 2) / slider_w;
            if (new_zoom >= SCREENSHOT_ZOOM_LEVELS) new_zoom = SCREENSHOT_ZOOM_LEVELS - 1;
            if (new_zoom != scon->screenshot_zoom_level) {
                scon->screenshot_zoom_level = new_zoom;
                scon->screenshot_scroll_x = 0;
                scon->screenshot_scroll_y = 0;
                tizen_draw_screenshot_dialog(scon);
            }
        }
        
        if (scon->screenshot_hovered_btn != new_hover) {
            scon->screenshot_hovered_btn = new_hover;
            tizen_draw_screenshot_dialog(scon);
        }
    } else if (scon->screenshot_hovered_btn != SCREENSHOT_BTN_NONE) {
        scon->screenshot_hovered_btn = SCREENSHOT_BTN_NONE;
        tizen_draw_screenshot_dialog(scon);
    }
    
    return true;
}
