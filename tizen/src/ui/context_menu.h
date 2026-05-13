/*
 * Tizen QEMU Context Menu
 * 
 * Right-click context menu implementation for Tizen emulator
 */

#ifndef TIZEN_CONTEXT_MENU_H
#define TIZEN_CONTEXT_MENU_H

#include "ui/sdl2.h"
#include "ui_common.h"

/* Context menu item labels - exposed for sdl2.c */
extern const char *context_menu_labels[CONTEXT_MENU_ITEM_COUNT];

/* Context menu item icons */
extern const char *context_menu_icons[CONTEXT_MENU_ITEM_COUNT];

/* Submenu label arrays - exposed for sdl2.c */
extern const char **rotate_submenu_labels_ptr;
extern const char **scale_submenu_labels_ptr;
extern const char **advanced_submenu_labels_ptr;
extern const char **controller_submenu_labels_ptr;

/* Backward compatible macros for direct array access */
#define rotate_submenu_labels      (rotate_submenu_labels_ptr)
#define scale_submenu_labels       (scale_submenu_labels_ptr)
#define advanced_submenu_labels    (advanced_submenu_labels_ptr)
#define controller_submenu_labels  (controller_submenu_labels_ptr)

/* Force Close / Force Reboot dialog constants */
#define FORCE_CLOSE_DIALOG_WIDTH       480
#define FORCE_CLOSE_DIALOG_HEIGHT      150
#define FORCE_CLOSE_DIALOG_BUTTON_WIDTH 80
#define FORCE_CLOSE_DIALOG_BUTTON_HEIGHT 30
#define FORCE_CLOSE_DIALOG_BUTTON_Y    100

/* Dialog type: distinguishes Force Close vs Force Reboot */
#define FORCE_CLOSE_DIALOG_TYPE_CLOSE   0
#define FORCE_CLOSE_DIALOG_TYPE_REBOOT  1

/* Hardware reboot delay (ms) — gives guest OS time for graceful reboot */
#define HARDWARE_REBOOT_INTERVAL_MS     1000

/**
 * Initialize context menu resources
 */
void tizen_context_menu_init(void);

/**
 * Clean up context menu resources
 */
void tizen_context_menu_cleanup(void);

/**
 * Show the context menu at the specified position
 */
void tizen_show_context_menu(struct sdl2_console *scon, int x, int y);

/**
 * Hide the context menu
 */
void tizen_hide_context_menu(struct sdl2_console *scon);

/**
 * Check if a point is within the context menu
 */
bool tizen_is_point_in_context_menu(struct sdl2_console *scon, int x, int y);

/**
 * Get the context menu item at the specified position
 */
int tizen_get_context_menu_item_at(struct sdl2_console *scon, int x, int y);

/**
 * Draw the context menu
 */
void tizen_draw_context_menu(struct sdl2_console *scon);

/**
 * Handle context menu events from the popup window
 */
void tizen_handle_popup_window_event(struct sdl2_console *scon, SDL_Event *ev);

/**
 * Handle context menu events from the main window
 */
void tizen_handle_context_menu_event(struct sdl2_console *scon, SDL_Event *ev);

/**
 * Destroy context menu resources for a console
 */
void tizen_destroy_context_menu(struct sdl2_console *scon);

/**
 * Force reboot timer callback — performs hardware-level VM reset.
 * Called after the 1-second delay following a Force Reboot confirmation.
 */
void force_reboot_timer_cb(void *opaque);

/**
 * Handle polling-based events for all context menu related UI
 * (force close dialog, about window, context menu hover/click)
 * Called from sdl2_poll_events each frame
 */
void tizen_handle_context_menu_polling(struct sdl2_console *scon);

#endif /* TIZEN_CONTEXT_MENU_H */
