/*
 * Tizen QEMU Screenshot Implementation
 *
 * Screenshot capture and preview dialog
 */

#ifndef TIZEN_SCREENSHOT_H
#define TIZEN_SCREENSHOT_H

#include "ui/sdl2.h"
#include "ui_common.h"

/* Screenshot dialog dimensions */
#define SCREENSHOT_DIALOG_WIDTH       640
#define SCREENSHOT_DIALOG_HEIGHT      520
#define SCREENSHOT_TOOLBAR_HEIGHT     40
#define SCREENSHOT_STATUSBAR_HEIGHT   24
#define SCREENSHOT_BTN_ICON_SIZE     26
#define SCREENSHOT_BTN_WIDTH          26
#define SCREENSHOT_BTN_HEIGHT         26
#define SCREENSHOT_BTN_Y             7

/* Zoom levels */
#define SCREENSHOT_ZOOM_LEVELS       7
#define SCREENSHOT_ZOOM_MIN          0
#define SCREENSHOT_ZOOM_DEFAULT      3  /* 100% */
#define SCREENSHOT_ZOOM_MAX          6

/* Button IDs for hover tracking */
#define SCREENSHOT_BTN_SAVE          0
#define SCREENSHOT_BTN_COPY          1
#define SCREENSHOT_BTN_REFRESH       2
#define SCREENSHOT_BTN_CLOSE         3
#define SCREENSHOT_BTN_NONE          -1

/**
 * Capture the current display and show screenshot dialog
 */
void tizen_show_screenshot_dialog(struct sdl2_console *scon);

/**
 * Hide the screenshot dialog
 */
void tizen_hide_screenshot_dialog(struct sdl2_console *scon);

/**
 * Draw the screenshot dialog
 */
void tizen_draw_screenshot_dialog(struct sdl2_console *scon);

/**
 * Destroy the screenshot dialog resources
 */
void tizen_destroy_screenshot_dialog(struct sdl2_console *scon);

/**
 * Capture the current display framebuffer to an SDL_Surface
 * Returns a new SDL_Surface that must be freed by caller, or NULL on failure
 */
SDL_Surface *tizen_capture_display(struct sdl2_console *scon);

/**
 * Save screenshot surface to a PNG/BMP file
 * Returns 0 on success, -1 on failure
 */
int tizen_save_screenshot(SDL_Surface *surface, const char *filepath);

/**
 * Get zoom percentage from zoom level index
 */
int tizen_screenshot_zoom_percent(int zoom_level);

/**
 * Generate default save path: ~/VM_name-timestamp.png
 * Caller must free the returned string with g_free()
 */
char *generate_screenshot_path(struct sdl2_console *scon);

/**
 * Handle screenshot dialog events (polling-based)
 * Returns true if events were handled (caller should skip other polling)
 */
bool tizen_handle_screenshot_events(struct sdl2_console *scon);

#endif /* TIZEN_SCREENSHOT_H */
