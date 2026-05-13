/*
 * Tizen SDL2 Event Handlers
 * 
 * Extracted Tizen-specific event handling from ui/sdl2.c
 * This module handles all Tizen-specific keyboard shortcuts, mouse events,
 * and polling operations for the emulator UI.
 */

#ifndef TIZEN_SDL2_EVENTS_H
#define TIZEN_SDL2_EVENTS_H

#include "ui/sdl2.h"
#include <SDL2/SDL.h>

/* =============================================================================
 * Event Handlers
 * ============================================================================= */

/**
 * Handle Tizen-specific keyboard shortcuts (Ctrl+Shift+...)
 * Called from handle_keydown() in sdl2.c
 * 
 * @param scon The SDL2 console
 * @param ev The SDL keyboard event
 * @return true if the event was handled, false otherwise
 */
bool tizen_handle_keydown_shortcuts(struct sdl2_console *scon, SDL_Event *ev);

/**
 * Handle Tizen-specific mouse motion events
 * Called from handle_mousemotion() in sdl2.c
 * 
 * @param scon The SDL2 console
 * @param ev The SDL mouse motion event
 * @return true if the event was handled, false otherwise
 */
bool tizen_handle_mousemotion(struct sdl2_console *scon, SDL_Event *ev);

/**
 * Handle Tizen-specific mouse button events
 * Called from handle_mousebutton() in sdl2.c
 * 
 * @param scon The SDL2 console
 * @param ev The SDL mouse button event
 * @return true if the event was handled, false otherwise
 */
bool tizen_handle_mousebutton(struct sdl2_console *scon, SDL_Event *ev);

/**
 * Handle Tizen-specific mouse wheel events
 * Called from handle_mousewheel() in sdl2.c
 * 
 * @param scon The SDL2 console
 * @param ev The SDL mouse wheel event
 * @return true if the event was handled, false otherwise
 */
bool tizen_handle_mousewheel(struct sdl2_console *scon, SDL_Event *ev);

/**
 * Handle Tizen-specific window events
 * Called from handle_windowevent() in sdl2.c
 * 
 * @param scon The SDL2 console
 * @param ev The SDL window event
 */
void tizen_handle_windowevent(struct sdl2_console *scon, SDL_Event *ev);

/* =============================================================================
 * Polling Handler
 * ============================================================================= */

/**
 * Handle Tizen-specific event routing during polling
 * Called from sdl2_poll_events() in sdl2.c for each event
 * 
 * Handles:
 * - Context menu popup window event routing
 * - Escape key for popup windows
 * - Popup window close buttons
 * 
 * @param scon The SDL2 console
 * @param ev The current SDL event being processed
 * @return true if the event was consumed by Tizen handlers
 */
bool tizen_poll_events(struct sdl2_console *scon, SDL_Event *ev);

/**
 * Handle Tizen-specific frame operations
 * Called from sdl2_poll_events() once per frame after event processing
 * 
 * Handles:
 * - Long press button checking
 * - Move mode polling
 * - Sidebar drag polling
 * - Screenshot dialog events
 * - Context menu close checking
 * - Focus-based menu closing
 * 
 * @param scon The SDL2 console
 */
void tizen_poll_frame_operations(struct sdl2_console *scon);

/* =============================================================================
 * Lifecycle Functions
 * ============================================================================= */

/**
 * Initialize Tizen-specific state for a console
 * Called from sdl2_display_init() in sdl2.c
 * 
 * @param scon The SDL2 console
 */
void tizen_sdl2_init(struct sdl2_console *scon);

/**
 * Clean up Tizen-specific resources for a console
 * Called from sdl_cleanup() in sdl2.c
 * 
 * @param scon The SDL2 console
 */
void tizen_sdl2_cleanup(struct sdl2_console *scon);

/**
 * Clean up Tizen-specific window resources
 * Called from sdl2_window_destroy() in sdl2.c
 * 
 * @param scon The SDL2 console
 */
void tizen_sdl2_window_destroy(struct sdl2_console *scon);

#endif /* TIZEN_SDL2_EVENTS_H */
