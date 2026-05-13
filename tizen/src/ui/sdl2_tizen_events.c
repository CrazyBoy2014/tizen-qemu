/*
 * Tizen SDL2 Event Handlers Implementation
 * 
 * Extracted Tizen-specific event handling from ui/sdl2.c
 */

#include "qemu/osdep.h"
#include "qemu/timer.h"
#include "ui/sdl2.h"
#include "sdl2_tizen_events.h"
#include "context_menu.h"
#include "screenshot.h"
#include "ui_common.h"
#include "tizen/src/emul_state.h"
#include "tizen/src/ecs/ecs.h"
#include "tizen/src/ui/shell_launch.h"
#include "tizen/src/ui/ecp_launch.h"
#include "tizen/src/hw/virtio/maru_virtio_input.h"

#include "util/new_debug_ch.h"

DECLARE_DEBUG_CHANNEL(ui);

/* External variables from sdl2.c */
extern struct sdl2_console *sdl2_console;
extern int sdl2_num_outputs;
extern SDL_Cursor *sdl_cursor_normal;
extern SDL_Cursor *sdl_cursor_hidden;
extern int gui_grab;
extern SDL_Cursor *guest_sprite;
extern bool guest_cursor;

/* =============================================================================
 * Window Scaling
 * ============================================================================= */

void tizen_scale_window(struct sdl2_console *scon, float scale_factor)
{
    int new_width, new_height;
    
    if (!scon->real_window || !scon->surface) {
        return;
    }
    
    /* Store the original surface dimensions if not already stored */
    if (scon->original_surface_width == 0 || scon->original_surface_height == 0) {
        scon->original_surface_width = surface_width(scon->surface);
        scon->original_surface_height = surface_height(scon->surface);
    }
    
    /* Store the new scale factor */
    scon->scale_factor = scale_factor;
    
    /* Calculate new window dimensions */
    new_width = (int)(scon->original_surface_width * scale_factor);
    new_height = (int)(scon->original_surface_height * scale_factor);
    
    /* Ensure minimum size */
    if (new_width < 160) new_width = 160;
    if (new_height < 120) new_height = 120;
    
    LOG_TRACE("[Scale] Scaling window to %.0f%% (%dx%d -> %dx%d)\n", 
           scale_factor * 100, scon->original_surface_width, scon->original_surface_height,
           new_width, new_height);
    
    /* Resize the window */
    SDL_SetWindowSize(scon->real_window, new_width, new_height);
    
    /* Update Tizen UI window position */
#ifdef CONFIG_OPENGL
    if (scon->opengl && scon->ui_window_initialized) {
        tizen_update_ui_window_position(scon);
    }
#endif
}

/* =============================================================================
 * Keyboard Shortcuts Handler
 * ============================================================================= */

bool tizen_handle_keydown_shortcuts(struct sdl2_console *scon, SDL_Event *ev)
{
    SDL_Keymod mod = SDL_GetModState();
    
    /* Tizen shortcuts require Ctrl+Shift */
    if (!((mod & KMOD_CTRL) && (mod & KMOD_SHIFT)) || ev->key.repeat) {
        return false;
    }
    
    /* Get the first console for operations that need it */
    struct sdl2_console *main_scon = &sdl2_console[0];
    
    switch (ev->key.keysym.scancode) {
    /* Hardware Key Shortcuts */
    case SDL_SCANCODE_F6:
        /* Menu key */
        maru_hwkey_event(KEY_PRESSED, HARD_KEY_MENU);
        scon->gui_keysym = true;
        LOG_TRACE("[Shortcut] Menu key (Ctrl+Shift+F6)\n");
        return true;
        
    case SDL_SCANCODE_F5:
        /* Home key */
        maru_hwkey_event(KEY_PRESSED, HARD_KEY_HOME);
        scon->gui_keysym = true;
        LOG_TRACE("[Shortcut] Home key (Ctrl+Shift+F5)\n");
        return true;
        
    case SDL_SCANCODE_F8:
        /* Power key */
        maru_hwkey_event(KEY_PRESSED, HARD_KEY_POWER);
        scon->gui_keysym = true;
        LOG_TRACE("[Shortcut] Power key (Ctrl+Shift+F8)\n");
        return true;
        
    case SDL_SCANCODE_LEFTBRACKET:
        /* Volume Down */
        maru_hwkey_event(KEY_PRESSED, HARD_KEY_VOL_DOWN);
        scon->gui_keysym = true;
        LOG_TRACE("[Shortcut] Volume Down (Ctrl+Shift+[)\n");
        return true;
        
    case SDL_SCANCODE_RIGHTBRACKET:
        /* Volume Up */
        maru_hwkey_event(KEY_PRESSED, HARD_KEY_VOL_UP);
        scon->gui_keysym = true;
        LOG_TRACE("[Shortcut] Volume Up (Ctrl+Shift+])\n");
        return true;
    
    /* Context Menu Shortcuts */
    case SDL_SCANCODE_F1:
        /* Detailed Info */
        tizen_show_detailed_info(main_scon);
        scon->gui_keysym = true;
        LOG_TRACE("[Shortcut] Detailed Info (Ctrl+Shift+F1)\n");
        return true;
        
    case SDL_SCANCODE_T:
        /* Toggle Always on Top */
        main_scon->always_on_top = !main_scon->always_on_top;
        if (main_scon->always_on_top) {
            SDL_SetWindowAlwaysOnTop(main_scon->real_window, SDL_TRUE);
        } else {
            SDL_SetWindowAlwaysOnTop(main_scon->real_window, SDL_FALSE);
        }
        scon->gui_keysym = true;
        LOG_TRACE("[Shortcut] Always on Top (Ctrl+Shift+T)\n");
        return true;
        
    case SDL_SCANCODE_M:
        /* Move mode */
        main_scon->move_mode_active = true;
        main_scon->move_waiting_for_click = true;
        static SDL_Cursor *move_cursor = NULL;
        if (!move_cursor) move_cursor = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_SIZEALL);
        if (move_cursor) SDL_SetCursor(move_cursor);
        SDL_ShowCursor(SDL_ENABLE);
        scon->gui_keysym = true;
        LOG_TRACE("[Shortcut] Move mode (Ctrl+Shift+M)\n");
        return true;
        
    case SDL_SCANCODE_LEFT:
        /* Rotate counterclockwise */
        LOG_TRACE("[Shortcut] Rotate Left (Ctrl+Shift+Left)\n");
        scon->gui_keysym = true;
        /* TODO: Implement rotation */
        return true;
        
    case SDL_SCANCODE_RIGHT:
        /* Rotate clockwise */
        LOG_TRACE("[Shortcut] Rotate Right (Ctrl+Shift+Right)\n");
        scon->gui_keysym = true;
        /* TODO: Implement rotation */
        return true;
        
    case SDL_SCANCODE_EQUALS:
        /* Scale up */
        if (main_scon->scale_factor < 1.0f) {
            float scale_factors[] = {0.25f, 0.5f, 0.75f, 1.0f};
            for (int i = 0; i < 4; i++) {
                if (main_scon->scale_factor < scale_factors[i] - 0.01f) {
                    tizen_scale_window(main_scon, scale_factors[i]);
                    break;
                }
            }
        }
        scon->gui_keysym = true;
        LOG_TRACE("[Shortcut] Scale Up (Ctrl+Shift+=)\n");
        return true;
        
    case SDL_SCANCODE_MINUS:
        /* Scale down */
        if (main_scon->scale_factor > 0.25f) {
            float scale_factors[] = {1.0f, 0.75f, 0.5f, 0.25f};
            for (int i = 0; i < 4; i++) {
                if (main_scon->scale_factor > scale_factors[i] + 0.01f) {
                    tizen_scale_window(main_scon, scale_factors[i]);
                    break;
                }
            }
        }
        scon->gui_keysym = true;
        LOG_TRACE("[Shortcut] Scale Down (Ctrl+Shift+-)\n");
        return true;
        
    case SDL_SCANCODE_F12:
        /* Screenshot */
        tizen_show_screenshot_dialog(main_scon);
        scon->gui_keysym = true;
        LOG_TRACE("[Shortcut] Screenshot (Ctrl+Shift+F12)\n");
        return true;
        
    case SDL_SCANCODE_S:
        /* SDB Shell */
        openShell(get_vm_name());
        scon->gui_keysym = true;
        LOG_TRACE("[Shortcut] Shell (Ctrl+Shift+S)\n");
        return true;
        
    case SDL_SCANCODE_P:
        /* Emulator Control Panel */
        slotControlPanel();
        scon->gui_keysym = true;
        LOG_TRACE("[Shortcut] Control Panel (Ctrl+Shift+P)\n");
        return true;
        
    case SDL_SCANCODE_DELETE:
        /* Force Reboot */
        main_scon->force_close_dialog_type = FORCE_CLOSE_DIALOG_TYPE_REBOOT;
        tizen_show_force_close_dialog(main_scon);
        scon->gui_keysym = true;
        LOG_TRACE("[Shortcut] Force Reboot (Ctrl+Shift+Del)\n");
        return true;
        
    case SDL_SCANCODE_F4:
        /* Close Emulator */
        main_scon->force_close_dialog_type = FORCE_CLOSE_DIALOG_TYPE_CLOSE;
        tizen_show_force_close_dialog(main_scon);
        scon->gui_keysym = true;
        LOG_TRACE("[Shortcut] Close (Ctrl+Shift+F4)\n");
        return true;
        
    default:
        return false;
    }
}

/* =============================================================================
 * Mouse Motion Handler
 * ============================================================================= */

bool tizen_handle_mousemotion(struct sdl2_console *scon, SDL_Event *ev)
{
#ifdef CONFIG_TIZEN_UI
    /* Move mode is handled by polling in tizen_poll_events for smoother movement */
    if (scon->move_mode_active) {
        return true;  /* Consume event but don't process here */
    }

    /* Handle context menu hover effects */
    if (scon->context_menu_visible) {
        tizen_handle_context_menu_event(scon, ev);
        return true;  /* If context menu is visible, don't send motion events to guest */
    }

    /* Check if this is an event from the Tizen UI window */
    if (scon->ui_window && SDL_GetWindowFromID(ev->motion.windowID) == scon->ui_window) {
        /* Show normal cursor when over UI window */
        SDL_ShowCursor(SDL_ENABLE);
        SDL_SetCursor(sdl_cursor_normal);
        
        /* Pass coordinates directly to Tizen UI */
        tizen_handle_mouse_motion(ev->motion.x, ev->motion.y);
        return true;  /* Don't send this event to the guest */
    }

    /* Check if mouse is in Tizen UI sidebar area (for the old approach where sidebar was part of main window) */
    int window_width, window_height;
    SDL_GetWindowSize(scon->real_window, &window_width, &window_height);
    int sidebar_x = window_width - TOOLBAR_WIDTH;
    
    if (ev->motion.x >= sidebar_x) {
        /* Show normal cursor when over sidebar, even in grab mode */
        SDL_ShowCursor(SDL_ENABLE);
        SDL_SetCursor(sdl_cursor_normal);
        
        /* Adjust coordinates relative to sidebar */
        int sidebar_relative_x = ev->motion.x - sidebar_x;
        tizen_handle_mouse_motion(sidebar_relative_x, ev->motion.y);
        return true;  /* Don't send this event to the guest */
    } else {
        /* If we're moving from sidebar to main area and in grab mode, restore grab cursor */
        if (gui_grab) {
            if (guest_cursor) {
                SDL_SetCursor(guest_sprite);
            } else {
                SDL_ShowCursor(SDL_ENABLE);
                SDL_SetCursor(sdl_cursor_hidden);
            }
        } else if (!scon->opts->has_show_cursor || !scon->opts->show_cursor) {
            /* Show normal cursor when not in grab mode and not over sidebar */
            SDL_ShowCursor(SDL_ENABLE);
            SDL_SetCursor(sdl_cursor_normal);
        }
    }

    /* Send touchscreen drag event when button is pressed */
    if (ev->motion.state & SDL_BUTTON_LMASK) {
        /* Scale coordinates for touchscreen */
        int scaled_x = ev->motion.x;
        int scaled_y = ev->motion.y;
        if (scon->scale_factor != 0.0f && scon->scale_factor != 1.0f) {
            scaled_x = (int)(ev->motion.x / scon->scale_factor);
            scaled_y = (int)(ev->motion.y / scon->scale_factor);
        }
        do_mouse_event(0, MOUSE_DRAG, scaled_x, scaled_y, scaled_x, scaled_y, 0);
    }
#endif /* CONFIG_TIZEN_UI */
    
    return false;  /* Let sdl2.c handle the standard mouse motion logic */
}

/* =============================================================================
 * Mouse Button Handler
 * ============================================================================= */

bool tizen_handle_mousebutton(struct sdl2_console *scon, SDL_Event *ev)
{
#ifdef CONFIG_TIZEN_UI
    SDL_MouseButtonEvent *bev = &ev->button;
    
    /* Handle move mode */
    if (scon->move_mode_active) {
        /* If waiting for first click, start the drag on mouse button down */
        if (scon->move_waiting_for_click && ev->type == SDL_MOUSEBUTTONDOWN && bev->button == SDL_BUTTON_LEFT) {
            scon->move_waiting_for_click = false;
            /* Get current mouse position and window position for drag */
            SDL_GetGlobalMouseState(&scon->move_start_x, &scon->move_start_y);
            SDL_GetWindowPosition(scon->real_window, &scon->move_window_start_x, &scon->move_window_start_y);
            LOG_TRACE("[Move] Drag started\n");
            return true;
        }
        
        /* Ignore mouse button up if still waiting for click (this happens from the context menu click) */
        if (scon->move_waiting_for_click && ev->type == SDL_MOUSEBUTTONUP) {
            return true;
        }
        
        /* Exit move mode on mouse button release (after dragging) */
        if (!scon->move_waiting_for_click && ev->type == SDL_MOUSEBUTTONUP) {
            scon->move_mode_active = false;
            scon->move_waiting_for_click = false;
            /* Restore normal cursor */
            SDL_SetCursor(sdl_cursor_normal);
            LOG_TRACE("[Move] Move mode deactivated\n");
            return true;
        }
    }
    
    /* Handle right-click context menu */
    if (bev->button == SDL_BUTTON_RIGHT && ev->type == SDL_MOUSEBUTTONDOWN) {
        /* Get mouse position relative to the window */
        int mouse_x, mouse_y;
        SDL_GetMouseState(&mouse_x, &mouse_y);
        
        /* Show context menu at mouse position */
        tizen_show_context_menu(scon, mouse_x, mouse_y);
        return true;  /* Don't send this event to the guest */
    }
    
    /* Handle context menu events */
    if (scon->context_menu_visible) {
        tizen_handle_context_menu_event(scon, ev);
        /* If context menu is visible, don't send events to guest */
        if (ev->type == SDL_MOUSEBUTTONDOWN || ev->type == SDL_MOUSEBUTTONUP) {
            return true;
        }
    }
    
    /* Check if this is an event from the Tizen UI window */
    if (scon->ui_window && SDL_GetWindowFromID(ev->button.windowID) == scon->ui_window) {
        /* Handle sidebar dragging for dock/undock */
        if (scon->sidebar_dragging) {
            if (ev->type == SDL_MOUSEBUTTONUP && bev->button == SDL_BUTTON_LEFT) {
                tizen_handle_sidebar_drag_end(scon);
                return true;
            }
            /* Swallow other events while dragging */
            return true;
        }
        
        /* Check if click is on the sidebar background (not on a button) to start drag */
        if (ev->type == SDL_MOUSEBUTTONDOWN && bev->button == SDL_BUTTON_LEFT) {
            /* Check if the click is NOT on any button — that means it's on the bezel/background */
            bool on_button = tizen_is_point_on_button(bev->x, bev->y);
            int global_mouse_x, global_mouse_y;
            SDL_GetGlobalMouseState(&global_mouse_x, &global_mouse_y);
            
            if (!on_button) {
                /* Start dragging the sidebar */
                tizen_handle_sidebar_drag_start(scon, global_mouse_x, global_mouse_y);
                return true;
            }
        }
        
        /* Show normal cursor when over UI window */
        SDL_ShowCursor(SDL_ENABLE);
        SDL_SetCursor(sdl_cursor_normal);
        
        /* Pass coordinates directly to Tizen UI */
        tizen_handle_button_event(scon, bev->x, bev->y, ev->type == SDL_MOUSEBUTTONDOWN);
        return true;  /* Don't send this event to the guest */
    }
    
    /* Check if mouse is in Tizen UI sidebar area */
    int window_width, window_height;
    SDL_GetWindowSize(scon->real_window, &window_width, &window_height);
    int sidebar_x = window_width - TOOLBAR_WIDTH;
    
    if (bev->x >= sidebar_x) {
        /* Show normal cursor when over sidebar, even in grab mode */
        SDL_ShowCursor(SDL_ENABLE);
        SDL_SetCursor(sdl_cursor_normal);
        
        /* Adjust coordinates relative to sidebar */
        int sidebar_relative_x = bev->x - sidebar_x;
        tizen_handle_button_event(scon, sidebar_relative_x, bev->y, ev->type == SDL_MOUSEBUTTONDOWN);
        return true;  /* Don't send this event to the guest */
    }

    /* Forward mouse events to touchscreen simulation */
    int scaled_x = bev->x;
    int scaled_y = bev->y;
    if (scon->scale_factor != 0.0f && scon->scale_factor != 1.0f) {
        scaled_x = (int)(bev->x / scon->scale_factor);
        scaled_y = (int)(bev->y / scon->scale_factor);
    }
    
    if (ev->type == SDL_MOUSEBUTTONDOWN) {
        /* Send touchscreen press event */
        do_mouse_event(0, MOUSE_DOWN, scaled_x, scaled_y, scaled_x, scaled_y, 0);
        /* Note: We return false here to let sdl2.c also send the mouse event to guest OS */
    } else {
        /* Send touchscreen release event */
        do_mouse_event(0, MOUSE_UP, scaled_x, scaled_y, scaled_x, scaled_y, 0);
    }
#endif /* CONFIG_TIZEN_UI */
    
    return false;  /* Let sdl2.c handle the standard mouse button logic */
}

/* =============================================================================
 * Mouse Wheel Handler
 * ============================================================================= */

bool tizen_handle_mousewheel(struct sdl2_console *scon, SDL_Event *ev)
{
    SDL_MouseWheelEvent *wev = &ev->wheel;

    /* First check if this is a scroll in any detailed info window */
    for (int i = 0; i < sdl2_num_outputs; i++) {
        struct sdl2_console *check_scon = &sdl2_console[i];
        if (check_scon->detailed_info_visible && check_scon->detailed_info_window) {
            Uint32 detail_win_id = SDL_GetWindowID(check_scon->detailed_info_window);
            if (ev->wheel.windowID == detail_win_id) {
                /* Scroll the detailed info window */
                int direction = (wev->y > 0) ? -1 : 1;  /* Negative for up, positive for down */
                tizen_detailed_info_scroll(check_scon, direction);
                return true;
            }
        }
    }
    
    return false;  /* Let sdl2.c handle the standard mouse wheel logic */
}

/* =============================================================================
 * Window Event Handler
 * ============================================================================= */

void tizen_handle_windowevent(struct sdl2_console *scon, SDL_Event *ev)
{
    switch (ev->window.event) {
    case SDL_WINDOWEVENT_FOCUS_GAINED:
#ifdef CONFIG_TIZEN_UI
        /* If context menu is visible and focus returns to main window,
         * it means user clicked outside the menu - close it
         * BUT: Skip during grace period (submenu window creation causes brief focus shifts) */
        if (scon->context_menu_visible) {
            int64_t elapsed = qemu_clock_get_ms(QEMU_CLOCK_REALTIME) - scon->context_menu_open_time;
            if (elapsed > 1000) {  /* Only close if outside grace period (1000ms for slow systems) */
                /* Cancel any pending close check */
                scon->context_menu_close_pending = false;
                /* Close the context menu since focus is returning to main window */
                tizen_hide_context_menu(scon);
            }
        }
#endif
        break;
        
    case SDL_WINDOWEVENT_FOCUS_LOST:
#ifdef CONFIG_TIZEN_UI
        /* Auto-close context menu when focus leaves our app entirely */
        /* Check if focus is going to one of our popup windows */
        if (scon->context_menu_visible) {
            /* Small delay to let the focus transition complete */
            scon->context_menu_close_pending = true;
            scon->context_menu_close_check_time = qemu_clock_get_ms(QEMU_CLOCK_REALTIME) + 10; /* 10ms delay */
        }
#endif
        break;
        
    case SDL_WINDOWEVENT_MINIMIZED:
#ifdef CONFIG_TIZEN_UI
        /* Auto-close context menu when window is minimized */
        if (scon->context_menu_visible) {
            tizen_hide_context_menu(scon);
        }
#endif
        break;
        
    case SDL_WINDOWEVENT_MOVED:
#ifdef CONFIG_OPENGL
        /* Update Tizen UI window position when main window moves */
        if (scon->opengl && scon->ui_window_initialized) {
            tizen_update_ui_window_position(scon);
        }
#endif
        break;
    }
}

/* =============================================================================
 * Polling Handler
 * ============================================================================= */

bool tizen_poll_events(struct sdl2_console *scon, SDL_Event *ev)
{
#ifdef CONFIG_TIZEN_UI
    /* Handle context menu popup window events */
    if (scon->context_menu_visible && scon->context_menu_window) {
        Uint32 popup_window_id = SDL_GetWindowID(scon->context_menu_window);
        
        /* Handle events from the popup window */
        if ((ev->type == SDL_MOUSEMOTION && ev->motion.windowID == popup_window_id) ||
            (ev->type == SDL_MOUSEBUTTONDOWN && ev->button.windowID == popup_window_id) ||
            (ev->type == SDL_MOUSEBUTTONUP && ev->button.windowID == popup_window_id) ||
            (ev->type == SDL_WINDOWEVENT && ev->window.windowID == popup_window_id)) {
            tizen_handle_popup_window_event(scon, ev);
            return true;
        }
        
        /* Handle events from submenu windows */
        bool is_submenu_event = false;
        
        /* Check rotate submenu window */
        if (scon->rotate_submenu_window && scon->rotate_submenu_visible) {
            Uint32 submenu_id = SDL_GetWindowID(scon->rotate_submenu_window);
            if ((ev->type == SDL_MOUSEMOTION && ev->motion.windowID == submenu_id) ||
                (ev->type == SDL_MOUSEBUTTONDOWN && ev->button.windowID == submenu_id) ||
                (ev->type == SDL_MOUSEBUTTONUP && ev->button.windowID == submenu_id) ||
                (ev->type == SDL_WINDOWEVENT && ev->window.windowID == submenu_id)) {
                tizen_handle_popup_window_event(scon, ev);
                is_submenu_event = true;
            }
        }
        
        /* Check scale submenu window */
        if (!is_submenu_event && scon->scale_submenu_window && scon->scale_submenu_visible) {
            Uint32 submenu_id = SDL_GetWindowID(scon->scale_submenu_window);
            if ((ev->type == SDL_MOUSEMOTION && ev->motion.windowID == submenu_id) ||
                (ev->type == SDL_MOUSEBUTTONDOWN && ev->button.windowID == submenu_id) ||
                (ev->type == SDL_MOUSEBUTTONUP && ev->button.windowID == submenu_id) ||
                (ev->type == SDL_WINDOWEVENT && ev->window.windowID == submenu_id)) {
                tizen_handle_popup_window_event(scon, ev);
                is_submenu_event = true;
            }
        }
        
        /* Check advanced submenu window */
        if (!is_submenu_event && scon->advanced_submenu_window && scon->advanced_submenu_visible) {
            Uint32 submenu_id = SDL_GetWindowID(scon->advanced_submenu_window);
            if ((ev->type == SDL_MOUSEMOTION && ev->motion.windowID == submenu_id) ||
                (ev->type == SDL_MOUSEBUTTONDOWN && ev->button.windowID == submenu_id) ||
                (ev->type == SDL_MOUSEBUTTONUP && ev->button.windowID == submenu_id) ||
                (ev->type == SDL_WINDOWEVENT && ev->window.windowID == submenu_id)) {
                tizen_handle_popup_window_event(scon, ev);
                is_submenu_event = true;
            }
        }
        
        /* Check controller submenu window */
        if (!is_submenu_event && scon->controller_submenu_window && scon->controller_submenu_visible) {
            Uint32 submenu_id = SDL_GetWindowID(scon->controller_submenu_window);
            if ((ev->type == SDL_MOUSEMOTION && ev->motion.windowID == submenu_id) ||
                (ev->type == SDL_MOUSEBUTTONDOWN && ev->button.windowID == submenu_id) ||
                (ev->type == SDL_MOUSEBUTTONUP && ev->button.windowID == submenu_id) ||
                (ev->type == SDL_WINDOWEVENT && ev->window.windowID == submenu_id)) {
                tizen_handle_popup_window_event(scon, ev);
                is_submenu_event = true;
            }
        }
        
        if (is_submenu_event) {
            return true;
        }
    }
    
    /* Close context menu on Escape key */
    if (ev->type == SDL_KEYDOWN && ev->key.keysym.sym == SDLK_ESCAPE) {
        if (scon->context_menu_visible) {
            tizen_hide_context_menu(scon);
            return true;
        }
        /* Close detailed info window on Escape key */
        if (scon->detailed_info_visible) {
            tizen_hide_detailed_info(scon);
            return true;
        }
        /* Close about window on Escape key */
        if (scon->about_window_visible) {
            tizen_hide_about_window(scon);
            return true;
        }
        /* Close screenshot window on Escape key */
        if (scon->screenshot_visible) {
            tizen_hide_screenshot_dialog(scon);
            return true;
        }
    }
    
    /* Handle popup window close buttons (X) */
    if (ev->type == SDL_WINDOWEVENT && ev->window.event == SDL_WINDOWEVENT_CLOSE) {
        bool handled = false;
        for (int i = 0; i < sdl2_num_outputs && !handled; i++) {
            struct sdl2_console *check_scon = &sdl2_console[i];
            /* Check detailed info window */
            if (check_scon->detailed_info_window && check_scon->detailed_info_visible) {
                Uint32 win_id = SDL_GetWindowID(check_scon->detailed_info_window);
                if (win_id == ev->window.windowID) {
                    tizen_hide_detailed_info(check_scon);
                    handled = true;
                }
            }
            /* Check about window */
            if (!handled && check_scon->about_window && check_scon->about_window_visible) {
                Uint32 win_id = SDL_GetWindowID(check_scon->about_window);
                if (win_id == ev->window.windowID) {
                    tizen_hide_about_window(check_scon);
                    handled = true;
                }
            }
            /* Check screenshot window */
            if (!handled && check_scon->screenshot_window && check_scon->screenshot_visible) {
                Uint32 win_id = SDL_GetWindowID(check_scon->screenshot_window);
                if (win_id == ev->window.windowID) {
                    tizen_hide_screenshot_dialog(check_scon);
                    handled = true;
                }
            }
        }
        if (handled) {
            return true;
        }
    }
    
    /* Handle popup window resize/expose - redraw */
    if (ev->type == SDL_WINDOWEVENT && 
        (ev->window.event == SDL_WINDOWEVENT_RESIZED || 
         ev->window.event == SDL_WINDOWEVENT_EXPOSED)) {
        bool handled = false;
        for (int i = 0; i < sdl2_num_outputs && !handled; i++) {
            struct sdl2_console *check_scon = &sdl2_console[i];
            if (check_scon->detailed_info_window && check_scon->detailed_info_visible) {
                Uint32 win_id = SDL_GetWindowID(check_scon->detailed_info_window);
                if (win_id == ev->window.windowID) {
                    tizen_draw_detailed_info(check_scon);
                    handled = true;
                }
            }
            if (!handled && check_scon->screenshot_window && check_scon->screenshot_visible) {
                Uint32 win_id = SDL_GetWindowID(check_scon->screenshot_window);
                if (win_id == ev->window.windowID) {
                    tizen_draw_screenshot_dialog(check_scon);
                    handled = true;
                }
            }
        }
        if (handled) {
            return true;
        }
    }
#endif /* CONFIG_TIZEN_UI */
    
    return false;  /* Event not consumed by Tizen handlers */
}

/* =============================================================================
 * Polling Operations (called each frame from sdl2_poll_events)
 * ============================================================================= */

void tizen_poll_frame_operations(struct sdl2_console *scon)
{
#ifdef CONFIG_TIZEN_UI
    /* Check for long press buttons */
    tizen_check_long_press();
    
    /* Handle move mode with polling for smoother movement */
    if (scon->move_mode_active) {
        int global_mouse_x, global_mouse_y;
        Uint32 mouse_state = SDL_GetGlobalMouseState(&global_mouse_x, &global_mouse_y);
        
        /* Only move if mouse button is pressed (dragging) */
        if (mouse_state & SDL_BUTTON_LMASK) {
            /* Calculate new window position */
            int new_x = scon->move_window_start_x + (global_mouse_x - scon->move_start_x);
            int new_y = scon->move_window_start_y + (global_mouse_y - scon->move_start_y);
            
            /* Move the main window */
            SDL_SetWindowPosition(scon->real_window, new_x, new_y);
            
            /* Also update the Tizen UI sidebar window position */
#ifdef CONFIG_OPENGL
            if (scon->opengl && scon->ui_window_initialized) {
                tizen_update_ui_window_position(scon);
            }
#endif
        }
    }
    
    /* Handle sidebar dragging with polling for smooth dock/undock */
    if (scon->sidebar_dragging) {
        int global_mouse_x, global_mouse_y;
        Uint32 mouse_state = SDL_GetGlobalMouseState(&global_mouse_x, &global_mouse_y);
        
        if (mouse_state & SDL_BUTTON_LMASK) {
            tizen_handle_sidebar_drag_motion(scon, global_mouse_x, global_mouse_y);
        } else {
            /* Mouse button released but we may not have received the event — end drag */
            tizen_handle_sidebar_drag_end(scon);
        }
    }
    
    /* Handle screenshot dialog events via screenshot.c */
    tizen_handle_screenshot_events(scon);
    
    /* Handle delayed context menu close check after focus lost */
    if (scon->context_menu_close_pending && 
        qemu_clock_get_ms(QEMU_CLOCK_REALTIME) >= scon->context_menu_close_check_time) {
        /* Respect grace period - don't close if menu/submenu was just opened */
        int64_t elapsed_since_open = qemu_clock_get_ms(QEMU_CLOCK_REALTIME) - scon->context_menu_open_time;
        if (elapsed_since_open < 500) {
            /* Still in grace period, re-schedule the check for after the grace period */
            scon->context_menu_close_check_time = scon->context_menu_open_time + 500;
        } else {
            scon->context_menu_close_pending = false;
            
            /* Check if any of our windows still have focus OR mouse is over them */
            bool any_focused = false;
            
            /* Get global mouse position for bounds checking */
            int global_mouse_x, global_mouse_y;
            SDL_GetGlobalMouseState(&global_mouse_x, &global_mouse_y);
            
            /* Check main window */
            if (scon->real_window && (SDL_GetWindowFlags(scon->real_window) & SDL_WINDOW_INPUT_FOCUS)) {
                any_focused = true;
            }
            /* Check UI window */
            if (!any_focused && scon->ui_window && (SDL_GetWindowFlags(scon->ui_window) & SDL_WINDOW_INPUT_FOCUS)) {
                any_focused = true;
            }
            /* Check context menu window - also check mouse focus and mouse position */
            if (!any_focused && scon->context_menu_window) {
                Uint32 flags = SDL_GetWindowFlags(scon->context_menu_window);
                if ((flags & SDL_WINDOW_INPUT_FOCUS) || (flags & SDL_WINDOW_MOUSE_FOCUS)) {
                    any_focused = true;
                } else if (flags & SDL_WINDOW_SHOWN) {
                    int win_x, win_y, win_w, win_h;
                    SDL_GetWindowPosition(scon->context_menu_window, &win_x, &win_y);
                    SDL_GetWindowSize(scon->context_menu_window, &win_w, &win_h);
                    if (global_mouse_x >= win_x && global_mouse_x < win_x + win_w &&
                        global_mouse_y >= win_y && global_mouse_y < win_y + win_h) {
                        any_focused = true;
                    }
                }
            }
            /* Check submenu windows */
            if (!any_focused && scon->rotate_submenu_window) {
                Uint32 flags = SDL_GetWindowFlags(scon->rotate_submenu_window);
                if ((flags & SDL_WINDOW_INPUT_FOCUS) || (flags & SDL_WINDOW_MOUSE_FOCUS)) {
                    any_focused = true;
                } else if (flags & SDL_WINDOW_SHOWN) {
                    int win_x, win_y, win_w, win_h;
                    SDL_GetWindowPosition(scon->rotate_submenu_window, &win_x, &win_y);
                    SDL_GetWindowSize(scon->rotate_submenu_window, &win_w, &win_h);
                    if (global_mouse_x >= win_x && global_mouse_x < win_x + win_w &&
                        global_mouse_y >= win_y && global_mouse_y < win_y + win_h) {
                        any_focused = true;
                    }
                }
            }
            if (!any_focused && scon->scale_submenu_window) {
                Uint32 flags = SDL_GetWindowFlags(scon->scale_submenu_window);
                if ((flags & SDL_WINDOW_INPUT_FOCUS) || (flags & SDL_WINDOW_MOUSE_FOCUS)) {
                    any_focused = true;
                } else if (flags & SDL_WINDOW_SHOWN) {
                    int win_x, win_y, win_w, win_h;
                    SDL_GetWindowPosition(scon->scale_submenu_window, &win_x, &win_y);
                    SDL_GetWindowSize(scon->scale_submenu_window, &win_w, &win_h);
                    if (global_mouse_x >= win_x && global_mouse_x < win_x + win_w &&
                        global_mouse_y >= win_y && global_mouse_y < win_y + win_h) {
                        any_focused = true;
                    }
                }
            }
            if (!any_focused && scon->advanced_submenu_window) {
                Uint32 flags = SDL_GetWindowFlags(scon->advanced_submenu_window);
                if ((flags & SDL_WINDOW_INPUT_FOCUS) || (flags & SDL_WINDOW_MOUSE_FOCUS)) {
                    any_focused = true;
                } else if (flags & SDL_WINDOW_SHOWN) {
                    int win_x, win_y, win_w, win_h;
                    SDL_GetWindowPosition(scon->advanced_submenu_window, &win_x, &win_y);
                    SDL_GetWindowSize(scon->advanced_submenu_window, &win_w, &win_h);
                    if (global_mouse_x >= win_x && global_mouse_x < win_x + win_w &&
                        global_mouse_y >= win_y && global_mouse_y < win_y + win_h) {
                        any_focused = true;
                    }
                }
            }
            if (!any_focused && scon->controller_submenu_window) {
                Uint32 flags = SDL_GetWindowFlags(scon->controller_submenu_window);
                if ((flags & SDL_WINDOW_INPUT_FOCUS) || (flags & SDL_WINDOW_MOUSE_FOCUS)) {
                    any_focused = true;
                } else if (flags & SDL_WINDOW_SHOWN) {
                    int win_x, win_y, win_w, win_h;
                    SDL_GetWindowPosition(scon->controller_submenu_window, &win_x, &win_y);
                    SDL_GetWindowSize(scon->controller_submenu_window, &win_w, &win_h);
                    if (global_mouse_x >= win_x && global_mouse_x < win_x + win_w &&
                        global_mouse_y >= win_y && global_mouse_y < win_y + win_h) {
                        any_focused = true;
                    }
                }
            }
            
            /* If none of our windows have focus and mouse is not over any popup, close the context menu */
            if (!any_focused && scon->context_menu_visible) {
                tizen_hide_context_menu(scon);
            }
        }
    }
    
    /* Always check: if context menu is visible but main window lost INPUT focus to another app, close it */
    /* Grace period: Skip focus check for first 1000ms after menu opens to allow focus transition */
    if (scon->context_menu_visible && scon->real_window) {
        int64_t elapsed = qemu_clock_get_ms(QEMU_CLOCK_REALTIME) - scon->context_menu_open_time;
        
        if (elapsed > 1000) {  /* 1000ms grace period for slow systems */
            Uint32 main_flags = SDL_GetWindowFlags(scon->real_window);
            bool main_has_input_focus = (main_flags & SDL_WINDOW_INPUT_FOCUS);
            
            /* Also check if our popup windows have input focus OR mouse focus */
            bool popup_has_focus = false;
            
            /* Get global mouse position to check against popup window bounds */
            int global_mouse_x, global_mouse_y;
            SDL_GetGlobalMouseState(&global_mouse_x, &global_mouse_y);
            
            if (scon->context_menu_window) {
                Uint32 flags = SDL_GetWindowFlags(scon->context_menu_window);
                if ((flags & SDL_WINDOW_INPUT_FOCUS) || (flags & SDL_WINDOW_MOUSE_FOCUS)) {
                    popup_has_focus = true;
                } else if (flags & SDL_WINDOW_SHOWN) {
                    int win_x, win_y, win_w, win_h;
                    SDL_GetWindowPosition(scon->context_menu_window, &win_x, &win_y);
                    SDL_GetWindowSize(scon->context_menu_window, &win_w, &win_h);
                    if (global_mouse_x >= win_x && global_mouse_x < win_x + win_w &&
                        global_mouse_y >= win_y && global_mouse_y < win_y + win_h) {
                        popup_has_focus = true;
                    }
                }
            }
            if (!popup_has_focus && scon->rotate_submenu_window) {
                Uint32 flags = SDL_GetWindowFlags(scon->rotate_submenu_window);
                if (flags & SDL_WINDOW_SHOWN) {
                    int win_x, win_y, win_w, win_h;
                    SDL_GetWindowPosition(scon->rotate_submenu_window, &win_x, &win_y);
                    SDL_GetWindowSize(scon->rotate_submenu_window, &win_w, &win_h);
                    if (global_mouse_x >= win_x && global_mouse_x < win_x + win_w &&
                        global_mouse_y >= win_y && global_mouse_y < win_y + win_h) {
                        popup_has_focus = true;
                    }
                }
            }
            if (!popup_has_focus && scon->scale_submenu_window) {
                Uint32 flags = SDL_GetWindowFlags(scon->scale_submenu_window);
                if (flags & SDL_WINDOW_SHOWN) {
                    int win_x, win_y, win_w, win_h;
                    SDL_GetWindowPosition(scon->scale_submenu_window, &win_x, &win_y);
                    SDL_GetWindowSize(scon->scale_submenu_window, &win_w, &win_h);
                    if (global_mouse_x >= win_x && global_mouse_x < win_x + win_w &&
                        global_mouse_y >= win_y && global_mouse_y < win_y + win_h) {
                        popup_has_focus = true;
                    }
                }
            }
            if (!popup_has_focus && scon->advanced_submenu_window) {
                Uint32 flags = SDL_GetWindowFlags(scon->advanced_submenu_window);
                if (flags & SDL_WINDOW_SHOWN) {
                    int win_x, win_y, win_w, win_h;
                    SDL_GetWindowPosition(scon->advanced_submenu_window, &win_x, &win_y);
                    SDL_GetWindowSize(scon->advanced_submenu_window, &win_w, &win_h);
                    if (global_mouse_x >= win_x && global_mouse_x < win_x + win_w &&
                        global_mouse_y >= win_y && global_mouse_y < win_y + win_h) {
                        popup_has_focus = true;
                    }
                }
            }
            if (!popup_has_focus && scon->controller_submenu_window) {
                Uint32 flags = SDL_GetWindowFlags(scon->controller_submenu_window);
                if (flags & SDL_WINDOW_SHOWN) {
                    int win_x, win_y, win_w, win_h;
                    SDL_GetWindowPosition(scon->controller_submenu_window, &win_x, &win_y);
                    SDL_GetWindowSize(scon->controller_submenu_window, &win_w, &win_h);
                    if (global_mouse_x >= win_x && global_mouse_x < win_x + win_w &&
                        global_mouse_y >= win_y && global_mouse_y < win_y + win_h) {
                        popup_has_focus = true;
                    }
                }
            }
            
            /* If neither main window nor popups have focus, close the context menu */
            if (!main_has_input_focus && !popup_has_focus) {
                tizen_hide_context_menu(scon);
            }
        }
    }
    
    /* Handle all context menu related polling (force close dialog, about window, context menu) */
    tizen_handle_context_menu_polling(scon);
#endif /* CONFIG_TIZEN_UI */
}

/* =============================================================================
 * Lifecycle Functions
 * ============================================================================= */

void tizen_sdl2_init(struct sdl2_console *scon)
{
#ifdef CONFIG_TIZEN_UI
    scon->scale_factor = 1.0f;  /* Initialize scale factor to 100% */
    scon->sidebar_visible = true;  /* Sidebar is visible by default */
    scon->dock_position = TIZEN_DOCK_RIGHT_TOP;  /* Default: docked right-top */
    scon->sidebar_dragging = false;
    scon->drag_out_triggered = false;
    scon->recently_float_x = 0;
    scon->recently_float_y = 0;
    scon->rubber_band_window = NULL;
    scon->rubber_band_renderer = NULL;
#endif
}

void tizen_sdl2_cleanup(struct sdl2_console *scon)
{
#ifdef CONFIG_SDL_TTF
    sdl2_ttf_cleanup(scon);
#endif
    tizen_destroy_context_menu(scon);
}

void tizen_sdl2_window_destroy(struct sdl2_console *scon)
{
#ifdef CONFIG_OPENGL
    if (scon->opengl) {
        /* Clean up Tizen UI window (OpenGL path only) */
        tizen_cleanup_ui_window();
        if (scon->ui_renderer) {
            SDL_DestroyRenderer(scon->ui_renderer);
            scon->ui_renderer = NULL;
        }
        if (scon->ui_window) {
            SDL_DestroyWindow(scon->ui_window);
            scon->ui_window = NULL;
        }
        scon->ui_window_initialized = false;
    }
#endif

    /* Clean up context menu resources */
    tizen_destroy_context_menu(scon);
    
    /* Clean up context menu popup window */
    if (scon->context_menu_renderer) {
        SDL_DestroyRenderer(scon->context_menu_renderer);
        scon->context_menu_renderer = NULL;
    }
    if (scon->context_menu_window) {
        SDL_DestroyWindow(scon->context_menu_window);
        scon->context_menu_window = NULL;
    }
    scon->context_menu_initialized = false;
}
