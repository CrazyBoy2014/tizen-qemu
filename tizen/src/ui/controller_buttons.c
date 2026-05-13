/*
 * Controller Buttons - Button event handling and mouse interaction
 * 
 * This file handles button click events, mouse hover, and long press detection.
 */

#include "qemu/osdep.h"
#include "ui/sdl2.h"
#include "tizen/src/ui/controller.h"
#include "tizen/src/hw/virtio/maru_virtio_input.h"
#include "tizen/src/ui/screenshot.h"
#include "shell_launch.h"
#include "tizen/src/util/ui_operations.h"
#include "tizen/src/emul_state.h"
#include "ecp_launch.h"
#include <glib.h>

#include "util/new_debug_ch.h"

DECLARE_DEBUG_CHANNEL(ui);

// =============================================================================
// Long Press Detection
// =============================================================================

void tizen_check_long_press(void)
{
    if (!controller_buttons) return;
    
    Uint32 current_time = SDL_GetTicks();
    
    for (int i = 0; i < controller_button_count; i++) {
        if (controller_buttons[i].has_long_press && controller_buttons[i].pressed && 
            !controller_buttons[i].long_press_triggered) {
            
            Uint32 elapsed = current_time - controller_buttons[i].press_start_time;
            
            if (elapsed >= controller_buttons[i].long_press_duration) {
                // Long press detected! Send release event to complete the press-release cycle
                controller_buttons[i].long_press_triggered = true;
                
                const char *keyname = controller_buttons[i].info.keyname;
                int keycode = controller_buttons[i].info.keycode;

                LOG_TRACE("CONTROLLER: %s button long press triggered (keycode: %d)\n", 
                        keyname, keycode);
                if (keycode > 0) {
                    maru_hwkey_event(KEY_RELEASED, controller_buttons[i].info.keycode);
                }
            }
        }
    }
}

// =============================================================================
// Button Event Handling
// =============================================================================

void tizen_handle_button_event(struct sdl2_console *scon, int x, int y, bool pressed)
{
    if (!controller_buttons) return;

    for (int i = 0; i < controller_button_count; i++) {
        if ((x >= controller_buttons[i].rect.x) && (x < controller_buttons[i].rect.x + controller_buttons[i].rect.w) &&
            (y >= controller_buttons[i].rect.y) && (y < controller_buttons[i].rect.y + controller_buttons[i].rect.h)){
            
            controller_buttons[i].pressed = pressed;
            
            // Update current texture based on state
            if (pressed && controller_buttons[i].pressed_texture) {
                controller_buttons[i].current_texture = controller_buttons[i].pressed_texture;
            } else if (controller_buttons[i].hover_texture) {
                controller_buttons[i].current_texture = controller_buttons[i].hover_texture;
            } else {
                controller_buttons[i].current_texture = controller_buttons[i].texture;
            }

            const char *keyname = controller_buttons[i].info.keyname;
            int keycode = controller_buttons[i].info.keycode;
            
            // Print button press/release events
            if (pressed) {
                LOG_TRACE("CONTROLLER: Button %s pressed\n", keyname);
                
                // For buttons with long press support, record press time and send press event immediately
                if (controller_buttons[i].has_long_press) {
                    controller_buttons[i].press_start_time = SDL_GetTicks();
                    controller_buttons[i].long_press_triggered = false;

                    // Send press event immediately for dual keycode approach
                    LOG_TRACE("CONTROLLER: %s button pressed (keycode: %d)\n", keyname, keycode);
                    if (keycode > 0) {
                        maru_hwkey_event(KEY_PRESSED, keycode);
                    }
                }
            } else {
                LOG_TRACE("CONTROLLER: Button %s released (clicked)\n", keyname);
            }
            
            // Handle button click - send hardware key events
            if (pressed) {
                // For buttons with long press support, only send press event (release handled by timer or release)
                if (!controller_buttons[i].has_long_press) {
                    // Send events immediately for buttons without long press support

                    LOG_TRACE("CONTROLLER: %s button action triggered (keycode: %d)\n", keyname, keycode);
                    if (keycode > 0) {
                        do_hw_key_event(KEY_PRESSED, keycode);
                        do_hw_key_event(KEY_RELEASED, keycode);
                    }

                    if (g_ascii_strcasecmp(keyname, TIZEN_BUTTON_CONTROL_PANNEL) == 0) {
                        LOG_TRACE("CONTROLLER: Control panel button action triggered\n");
                        slotControlPanel();
                    } else if (g_ascii_strcasecmp(keyname, TIZEN_BUTTON_SHELL) == 0) {
                        openShell(get_vm_name());
                    }
                }
            } else {
                // Handle button release
                if (controller_buttons[i].has_long_press) {
                    // This is a button with long press support
                    if (controller_buttons[i].long_press_triggered) {
                        // LONG PRESS - release event already sent when timer expired
                        LOG_TRACE("CONTROLLER: Button %s long press completed\n", keyname);
                    } else {
                        // SHORT PRESS - send release event for the key that was pressed
                        LOG_TRACE("CONTROLLER: %s button short press release (keycode: %d)\n", keyname, keycode);
                        maru_hwkey_event(KEY_RELEASED, keycode);
                    }
                } else {
                    // Handle release for buttons without long press support (if needed)
                    LOG_TRACE("CONTROLLER: %s button action triggered\n", keyname);

                    if (g_ascii_strcasecmp(keyname, TIZEN_BUTTON_SCREENSHOT) == 0) {
                        tizen_show_screenshot_dialog(scon);
                    }
                }
            }
            break;
        }
    }
}

// =============================================================================
// Mouse Motion Handling
// =============================================================================

void tizen_handle_mouse_motion(int x, int y)
{
    if (!controller_buttons) return;
    
    for (int i = 0; i < controller_button_count; i++) {
        bool was_hovered = controller_buttons[i].hovered;
        controller_buttons[i].hovered = ((x >= controller_buttons[i].rect.x) && (x < controller_buttons[i].rect.x + controller_buttons[i].rect.w) &&
                              (y >= controller_buttons[i].rect.y) && (y < controller_buttons[i].rect.y + controller_buttons[i].rect.h));
        
        // Update texture if hover state changed and button is not pressed
        if (was_hovered != controller_buttons[i].hovered && !controller_buttons[i].pressed) {
            if (controller_buttons[i].hovered && controller_buttons[i].hover_texture) {
                controller_buttons[i].current_texture = controller_buttons[i].hover_texture;
            } else {
                controller_buttons[i].current_texture = controller_buttons[i].texture;
            }
        }
    }
}

// =============================================================================
// Point Detection
// =============================================================================

/* Check if a point is on a button (used by sdl2.c for drag detection) */
bool tizen_is_point_on_button(int x, int y)
{
    if (!controller_buttons) return false;
    
    for (int i = 0; i < controller_button_count; i++) {
        if ((x >= controller_buttons[i].rect.x) && (x < controller_buttons[i].rect.x + controller_buttons[i].rect.w) &&
            (y >= controller_buttons[i].rect.y) && (y < controller_buttons[i].rect.y + controller_buttons[i].rect.h)) {
            return true;
        }
    }
    return false;
}
