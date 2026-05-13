/*
 * Controller Window - Window creation, docking, and rendering
 * 
 * This file handles the sidebar window management, docking behavior,
 * and UI rendering.
 */

#include "qemu/osdep.h"
#include "ui/sdl2.h"
#include "tizen/src/ui/controller.h"
#include <glib.h>

#include "util/new_debug_ch.h"

DECLARE_DEBUG_CHANNEL(ui);

// =============================================================================
// Window Creation
// =============================================================================

void tizen_create_ui_window(struct sdl2_console *scon)
{
    if (!scon || scon->ui_window_initialized) {
        return;
    }
    
    // Only create UI window for the first console to avoid multiple windows
    static bool ui_window_created = false;
    if (ui_window_created) {
        return;
    }
    
    int main_x, main_y, main_w, main_h;
    SDL_GetWindowPosition(scon->real_window, &main_x, &main_y);
    SDL_GetWindowSize(scon->real_window, &main_w, &main_h);
    
    // Initialize Tizen UI buttons first to determine window size
    if (!controller_buttons) {
        tizen_create_buttons();
        tizen_print_controller_skin_info();
    }
    
    // Determine window size based on controller type
    int window_width = TOOLBAR_WIDTH;
    int window_height = main_h;
    
    TizenController *skin = get_controller_skin();
    if (skin && skin->has_controller_image && skin->image_width > 0) {
        // Use image dimensions for image-based controller
        window_width = skin->image_width;
        window_height = skin->image_height;
    } else {
        // For generated controller, use original surface height (independent of scale)
        if (scon->original_surface_height > 0) {
            window_height = scon->original_surface_height;
        }
    }
    
    LOG_TRACE("Creating UI window - main: %dx%d, controller: %dx%d\n", main_w, main_h, window_width, window_height);
    
    // Create UI window positioned to the right of main window
    // Note: We don't use SDL_WINDOW_ALWAYS_ON_TOP because we want the sidebar to 
    // move to background together with the main window. SDL_SetWindowModalFor will
    // keep it above the parent window but not above all other windows.
    scon->ui_window = SDL_CreateWindow(
        "Tizen UI",
        main_x + main_w,  // Position to the right of main window
        main_y,
        window_width,
        window_height,
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_BORDERLESS | SDL_WINDOW_SKIP_TASKBAR | SDL_WINDOW_ALLOW_HIGHDPI
    );
    
    if (!scon->ui_window) {
        fprintf(stderr, "Failed to create Tizen UI window: %s\n", SDL_GetError());
        return;
    }
    
    // Create renderer for UI window
    scon->ui_renderer = SDL_CreateRenderer(scon->ui_window, -1, 0);
    if (!scon->ui_renderer) {
        fprintf(stderr, "Failed to create UI renderer: %s\n", SDL_GetError());
        SDL_DestroyWindow(scon->ui_window);
        scon->ui_window = NULL;
        return;
    }
    
    // Make the UI window stay above the parent window (modal-like behavior)
    SDL_SetWindowModalFor(scon->ui_window, scon->real_window);
    
    scon->ui_window_initialized = true;
    ui_window_created = true;
    
    // Load textures after renderer is created
    if (controller_buttons) {
        tizen_load_button_textures(scon->ui_renderer);
    }
}

// =============================================================================
// Window Position Management
// =============================================================================

void tizen_update_ui_window_position(struct sdl2_console *scon)
{
    if (!scon || !scon->ui_window_initialized || !scon->ui_window) {
        return;
    }
    
    /* If floating, don't reposition (user controls position) */
    if (scon->dock_position == TIZEN_DOCK_NONE) {
        return;
    }
    
    int main_x, main_y, main_w, main_h;
    SDL_GetWindowPosition(scon->real_window, &main_x, &main_y);
    SDL_GetWindowSize(scon->real_window, &main_w, &main_h);
    
    /* Determine UI window size based on controller type */
    int ui_w = TOOLBAR_WIDTH;
    int ui_h = main_h;
    
    TizenController *skin = get_controller_skin();
    if (skin && skin->has_controller_image && skin->image_width > 0) {
        // Keep image-based controller at its original size
        ui_w = skin->image_width;
        ui_h = skin->image_height;
    } else {
        // For generated controller, use original surface height (independent of scale)
        if (scon->original_surface_height > 0) {
            ui_h = scon->original_surface_height;
        }
    }
    
    LOG_TRACE("UI window size: %dx%d, main window: %dx%d\n", ui_w, ui_h, main_w, main_h);
    
    /* Resize UI window */
    SDL_SetWindowSize(scon->ui_window, ui_w, ui_h);
    
    /* Calculate Y position based on dock alignment */
    int ui_y;
    switch (scon->dock_position) {
    case TIZEN_DOCK_RIGHT_TOP:
        ui_y = main_y;
        break;
    case TIZEN_DOCK_RIGHT_CENTER:
        /* Vertically centered if main window is taller than sidebar */
        ui_y = main_y + (main_h - ui_h) / 2;
        break;
    case TIZEN_DOCK_RIGHT_BOTTOM:
        ui_y = main_y + main_h - ui_h;  /* Aligned to bottom */
        break;
    default:
        ui_y = main_y;
        break;
    }
    
    /* Position UI window to the right of main window */
    SDL_SetWindowPosition(scon->ui_window, main_x + main_w, ui_y);
    LOG_TRACE("UI window positioned at (%d, %d)\n", main_x + main_w, ui_y);
}

// =============================================================================
// Image-based Controller Rendering
// =============================================================================

/**
 * Draw image-based controller
 * - Renders normalImage as background
 * - Overlays pressedImage regions for pressed buttons
 * - Draws white border for hovered buttons
 */
static void tizen_draw_image_controller(struct sdl2_console *scon)
{
    TizenController *skin = get_controller_skin();
    if (!skin || !skin->texture) {
        return;
    }
    
    // 1. Render entire normalImage as background
    SDL_RenderCopy(scon->ui_renderer, skin->texture, NULL, NULL);
    
    // 2. Overlay pressed button regions with pressedImage
    for (int i = 0; i < controller_button_count; i++) {
        if (controller_buttons[i].pressed && skin->pressed_texture) {
            SDL_Rect src_rect = {
                controller_buttons[i].rect.x,
                controller_buttons[i].rect.y,
                controller_buttons[i].rect.w,
                controller_buttons[i].rect.h
            };
            SDL_Rect dst_rect = src_rect;  // Same position
            SDL_RenderCopy(scon->ui_renderer, skin->pressed_texture, &src_rect, &dst_rect);
        }
    }
    
    // 3. Draw white border for hovered buttons (no fill)
    SDL_SetRenderDrawColor(scon->ui_renderer, 255, 255, 255, 255);
    for (int i = 0; i < controller_button_count; i++) {
        if (controller_buttons[i].hovered && !controller_buttons[i].pressed) {
            SDL_RenderDrawRect(scon->ui_renderer, &controller_buttons[i].rect);
        }
    }
    
    SDL_RenderPresent(scon->ui_renderer);
}

// =============================================================================
// Generated Controller Rendering
// =============================================================================

/**
 * Draw generated (non-image-based) controller sidebar
 * - Creates gradient background and draws buttons programmatically
 */
static void tizen_draw_generated_controller(struct sdl2_console *scon)
{
    int ui_w, ui_h;
    SDL_GetWindowSize(scon->ui_window, &ui_w, &ui_h);
    if (ui_h <= 0) ui_h = 1;

    // Draw Modern Background Gradient (Silver/Light Gray to Soft White)
    for (int y = 0; y < ui_h; y++) {
        Uint8 shade = (Uint8)(250 - (y * 15 / ui_h));
        SDL_SetRenderDrawColor(scon->ui_renderer, shade, shade, shade, 255);
        SDL_RenderDrawLine(scon->ui_renderer, 0, y, ui_w, y);
    }
    
    // Draw 3D-like border on the left to separate elegantly from the main emulator
    SDL_SetRenderDrawColor(scon->ui_renderer, 180, 180, 180, 255);
    SDL_RenderDrawLine(scon->ui_renderer, 0, 0, 0, ui_h);
    SDL_SetRenderDrawColor(scon->ui_renderer, 255, 255, 255, 255);
    SDL_RenderDrawLine(scon->ui_renderer, 1, 0, 1, ui_h);

    // Dynamic horizontal centering logic
    int start_y = BUTTON_SPACING > 20 ? BUTTON_SPACING : 20; // Ensure adequate top padding
    int button_y = start_y;
    int center_x = (ui_w - BUTTON_SIZE) / 2;
    if (center_x < 0) center_x = 0;

    for (int i = 0; i < controller_button_count && controller_buttons; i++) {
        
        // Logical group separators (After Navigation [2] and Hardware Toggles [5])
        if (i > 0 && g_ascii_strcasecmp(controller_buttons[i - 1].info.form_name, controller_buttons[i].info.form_name) != 0) {
            button_y += 5;
            
            // Etched horizontal separator
            SDL_SetRenderDrawColor(scon->ui_renderer, 205, 205, 205, 255);
            SDL_RenderDrawLine(scon->ui_renderer, center_x - 4, button_y, center_x + BUTTON_SIZE + 4, button_y);
            SDL_SetRenderDrawColor(scon->ui_renderer, 255, 255, 255, 255);
            SDL_RenderDrawLine(scon->ui_renderer, center_x - 4, button_y + 1, center_x + BUTTON_SIZE + 4, button_y + 1);
            
            button_y += 10 + BUTTON_SPACING / 2;
        }

        controller_buttons[i].rect.x = center_x;
        controller_buttons[i].rect.y = button_y;
        controller_buttons[i].rect.w = BUTTON_SIZE;
        controller_buttons[i].rect.h = BUTTON_SIZE;
        
        // Render Textures if available
        if (controller_buttons[i].current_texture) {
            // Optional texture highlight when hovered but not pressed
            if (controller_buttons[i].hovered && !controller_buttons[i].pressed) {
                SDL_Rect highlight_rect = controller_buttons[i].rect;
                highlight_rect.x -= 2; highlight_rect.y -= 2; 
                highlight_rect.w += 4; highlight_rect.h += 4;
                SDL_SetRenderDrawColor(scon->ui_renderer, 230, 230, 230, 100);
                SDL_SetRenderDrawBlendMode(scon->ui_renderer, SDL_BLENDMODE_BLEND);
                SDL_RenderFillRect(scon->ui_renderer, &highlight_rect);
                SDL_SetRenderDrawBlendMode(scon->ui_renderer, SDL_BLENDMODE_NONE);
            }
            SDL_RenderCopy(scon->ui_renderer, controller_buttons[i].current_texture, NULL, &controller_buttons[i].rect);
        } else {
            // High-fidelity fallback generated buttons 
            // Modern, muted Material palette
            Uint8 base_colors[][3] = {
                {239, 83, 80},   // Soft Red - Menu
                {102, 187, 106}, // Soft Green - Home
                {66, 165, 245},  // Soft Blue - Back
                {255, 167, 38},  // Soft Orange - Power
                {171, 71, 188},  // Soft Purple - Volume Up
                {38, 198, 218},  // Soft Cyan - Volume Down
                {141, 110, 99},  // Soft Brown - Rotate
                {120, 144, 156}, // Blue Gray - Shell
                {255, 202, 40},  // Soft Amber - Control Panel
                {189, 189, 189}  // Light Gray - Screenshot
            };
            
            Uint8 r = base_colors[i % 10][0];
            Uint8 g = base_colors[i % 10][1];
            Uint8 b = base_colors[i % 10][2];

            // 3D Interaction: Draw drop shadow or visually depress the button
            if (!controller_buttons[i].pressed) {
                SDL_Rect shadow_rect = controller_buttons[i].rect;
                shadow_rect.y += 3;
                SDL_SetRenderDrawColor(scon->ui_renderer, 190, 190, 190, 255);
                SDL_RenderFillRect(scon->ui_renderer, &shadow_rect);
            } else {
                controller_buttons[i].rect.y += 2; // Shift down slightly when clicked
            }
            
            // Adjust base color based on active state
            if (controller_buttons[i].pressed) {
                // Darken heavily when pressed
                r = (Uint8)(r * 0.85); g = (Uint8)(g * 0.85); b = (Uint8)(b * 0.85);
            } else if (controller_buttons[i].hovered) {
                // Brighten cleanly when hovered
                r = (Uint8)(r + (255 - r) * 0.2);
                g = (Uint8)(g + (255 - g) * 0.2);
                b = (Uint8)(b + (255 - b) * 0.2);
            }
            
            // Draw main button body
            SDL_SetRenderDrawColor(scon->ui_renderer, r, g, b, 255);
            SDL_RenderFillRect(scon->ui_renderer, &controller_buttons[i].rect);
            
            // Draw clear definition border slightly darker than body
            SDL_SetRenderDrawColor(scon->ui_renderer, (Uint8)(r * 0.7), (Uint8)(g * 0.7), (Uint8)(b * 0.7), 255);
            SDL_RenderDrawRect(scon->ui_renderer, &controller_buttons[i].rect);

            // Revert Y-coordinate if shifted so interaction bounds are accurate on the next cycle
            if (controller_buttons[i].pressed) {
                controller_buttons[i].rect.y -= 2; 
            }
        }
        
        button_y += BUTTON_SIZE + BUTTON_SPACING;
        
        // Stop rendering if we run out of vertical bounds
        if (button_y + BUTTON_SIZE > ui_h) {
            break;
        }
    }
    
    SDL_RenderPresent(scon->ui_renderer);
}

// =============================================================================
// Sidebar Rendering
// =============================================================================

void tizen_draw_ui_sidebar(struct sdl2_console *scon)
{
    if (!scon || !scon->ui_renderer || !scon->ui_window || !scon->ui_window_initialized) {
        return;
    }
    
    TizenController *skin = get_controller_skin();
    
    if (skin && skin->has_controller_image && skin->texture) {
        // Image-based controller
        tizen_draw_image_controller(scon);
    } else {
        // Generated controller (gradient background + programmatically drawn buttons)
        tizen_draw_generated_controller(scon);
    }
}

// =============================================================================
// Cleanup
// =============================================================================

void tizen_cleanup_ui_window(void)
{
    // This function is called from sdl2_window_destroy, so we need to clean up
    // the global buttons as well since they were created for this window
    tizen_destroy_buttons();
    tizen_hide_rubber_band(NULL);
}

// =============================================================================
// Docking Functions
// =============================================================================

void tizen_dock_sidebar(struct sdl2_console *scon, TizenDockPosition position)
{
    if (!scon) return;
    
    scon->dock_position = position;
    scon->sidebar_visible = true;
    
    /* If UI window doesn't exist yet, create it */
    if (!scon->ui_window_initialized || !scon->ui_window) {
        tizen_create_ui_window(scon);
    }
    
    /* Position the sidebar docked to the right of the main window */
    tizen_update_ui_window_position(scon);
    
    if (scon->ui_window) {
        SDL_ShowWindow(scon->ui_window);
        SDL_RaiseWindow(scon->ui_window);
    }
    
    LOG_TRACE("[Dock] Sidebar docked at position %d\n", position);
}

void tizen_undock_sidebar(struct sdl2_console *scon, int float_x, int float_y)
{
    if (!scon) return;
    
    /* Save the floating position */
    scon->recently_float_x = float_x;
    scon->recently_float_y = float_y;
    scon->dock_position = TIZEN_DOCK_NONE;
    scon->sidebar_visible = true;
    
    /* If UI window doesn't exist yet, create it */
    if (!scon->ui_window_initialized || !scon->ui_window) {
        tizen_create_ui_window(scon);
    }
    
    /* Position the sidebar as a floating window at the given coordinates */
    if (scon->ui_window) {
        /* Determine UI window size based on controller type */
        int ui_w = TOOLBAR_WIDTH;
        int ui_h;
        SDL_GetWindowSize(scon->real_window, NULL, &ui_h);
        
        TizenController *skin = get_controller_skin();
        if (skin && skin->has_controller_image && skin->image_width > 0) {
            ui_w = skin->image_width;
            ui_h = skin->image_height;
        }
        
        SDL_SetWindowPosition(scon->ui_window, float_x, float_y);
        SDL_SetWindowSize(scon->ui_window, ui_w, ui_h);
        SDL_ShowWindow(scon->ui_window);
        SDL_RaiseWindow(scon->ui_window);
        
        LOG_TRACE("[Dock] Sidebar undocked to (%d, %d), size: %dx%d\n", float_x, float_y, ui_w, ui_h);
    }
}

void tizen_set_sidebar_visible(struct sdl2_console *scon, bool visible)
{
    if (!scon) return;
    
    scon->sidebar_visible = visible;
    
    if (visible) {
        /* Show the sidebar */
        if (!scon->ui_window_initialized || !scon->ui_window) {
            tizen_create_ui_window(scon);
        }
        if (scon->ui_window) {
            /* If docked, position it properly */
            if (scon->dock_position != TIZEN_DOCK_NONE) {
                tizen_update_ui_window_position(scon);
            } else if (scon->recently_float_x != 0 || scon->recently_float_y != 0) {
                /* Restore to last floating position */
                /* Determine UI window size based on controller type */
                int ui_w = TOOLBAR_WIDTH;
                int ui_h;
                SDL_GetWindowSize(scon->real_window, NULL, &ui_h);
                
                TizenController *skin = get_controller_skin();
                if (skin && skin->has_controller_image && skin->image_width > 0) {
                    ui_w = skin->image_width;
                    ui_h = skin->image_height;
                }
                
                SDL_SetWindowPosition(scon->ui_window, scon->recently_float_x, scon->recently_float_y);
                SDL_SetWindowSize(scon->ui_window, ui_w, ui_h);
                LOG_TRACE("Restoring floating window at (%d, %d), size: %dx%d\n", 
                         scon->recently_float_x, scon->recently_float_y, ui_w, ui_h);
            }
            SDL_ShowWindow(scon->ui_window);
            SDL_RaiseWindow(scon->ui_window);
        }
    } else {
        /* Hide the sidebar */
        if (scon->ui_window) {
            /* Save floating position before hiding */
            if (scon->dock_position == TIZEN_DOCK_NONE) {
                SDL_GetWindowPosition(scon->ui_window, &scon->recently_float_x, &scon->recently_float_y);
            }
            SDL_HideWindow(scon->ui_window);
        }
    }
}

// =============================================================================
// Drag Handling
// =============================================================================

void tizen_handle_sidebar_drag_start(struct sdl2_console *scon, int mouse_x, int mouse_y)
{
    if (!scon || !scon->ui_window) return;
    
    scon->sidebar_dragging = true;
    scon->drag_out_triggered = false;
    
    /* Record the starting mouse position (screen coordinates) */
    scon->drag_start_x = mouse_x;
    scon->drag_start_y = mouse_y;
    
    /* Record the current UI window position */
    SDL_GetWindowPosition(scon->ui_window, &scon->drag_window_start_x, &scon->drag_window_start_y);
    
    LOG_TRACE("[Dock] Drag start at (%d, %d), window at (%d, %d)\n",
           mouse_x, mouse_y, scon->drag_window_start_x, scon->drag_window_start_y);
}

void tizen_handle_sidebar_drag_motion(struct sdl2_console *scon, int mouse_x, int mouse_y)
{
    if (!scon || !scon->sidebar_dragging || !scon->ui_window) return;
    
    int dx = mouse_x - scon->drag_start_x;
    int dy = mouse_y - scon->drag_start_y;
    
    if (scon->dock_position != TIZEN_DOCK_NONE) {
        /* DOCKED mode: check if dragged far enough to trigger detach */
        if (!scon->drag_out_triggered) {
            if (abs(dx) > TIZEN_DRAG_THRESHOLD || abs(dy) > TIZEN_DRAG_THRESHOLD) {
                scon->drag_out_triggered = true;
                LOG_TRACE("[Dock] Drag-out threshold exceeded — showing rubber band\n");
            }
        }
        
        if (scon->drag_out_triggered) {
            /* Show rubber band at where the floating window would appear */
            int rubber_x = scon->drag_window_start_x + dx;
            int rubber_y = scon->drag_window_start_y + dy;
            int ui_w, ui_h;
            SDL_GetWindowSize(scon->ui_window, &ui_w, &ui_h);
            tizen_show_rubber_band(scon, rubber_x, rubber_y, ui_w, ui_h);
        }
    } else {
        /* FLOATING mode: move the window in real-time */
        int new_x = scon->drag_window_start_x + dx;
        int new_y = scon->drag_window_start_y + dy;
        SDL_SetWindowPosition(scon->ui_window, new_x, new_y);
        
        /* Check if near a dockable zone on the main window */
        int main_x, main_y, main_w, main_h;
        SDL_GetWindowPosition(scon->real_window, &main_x, &main_y);
        SDL_GetWindowSize(scon->real_window, &main_w, &main_h);
        
        int ui_h;
        SDL_GetWindowSize(scon->ui_window, NULL, &ui_h);
        
        TizenDockPosition zone = tizen_detect_dock_zone(scon, new_x, new_y, ui_h);
        
        if (zone != TIZEN_DOCK_NONE) {
            /* Show rubber band at the dock position */
            int dock_y;
            
            /* Determine rubber band size based on controller type */
            int rubber_w = TOOLBAR_WIDTH;
            int rubber_h = ui_h;
            TizenController *skin = get_controller_skin();
            if (skin && skin->has_controller_image && skin->image_width > 0) {
                rubber_w = skin->image_width;
                rubber_h = skin->image_height;
            }
            
            switch (zone) {
            case TIZEN_DOCK_RIGHT_TOP:
                dock_y = main_y;
                break;
            case TIZEN_DOCK_RIGHT_CENTER:
                dock_y = main_y + (main_h - rubber_h) / 2;
                break;
            case TIZEN_DOCK_RIGHT_BOTTOM:
                dock_y = main_y + main_h - rubber_h;
                break;
            default:
                dock_y = main_y;
                break;
            }
            
            tizen_show_rubber_band(scon, main_x + main_w, dock_y, rubber_w, rubber_h);
        } else {
            tizen_hide_rubber_band(scon);
        }
    }
}

void tizen_handle_sidebar_drag_end(struct sdl2_console *scon)
{
    if (!scon || !scon->sidebar_dragging) return;
    
    /* Save drag state before clearing */
    bool was_drag_out = scon->drag_out_triggered;
    int was_dock_position = scon->dock_position;
    
    scon->sidebar_dragging = false;
    scon->drag_out_triggered = false;
    tizen_hide_rubber_band(scon);
    
    if (was_dock_position != TIZEN_DOCK_NONE) {
        /* Was docked — check if drag-out was triggered */
        if (was_drag_out) {
            /* Detach: switch to floating mode */
            int global_mouse_x, global_mouse_y;
            SDL_GetGlobalMouseState(&global_mouse_x, &global_mouse_y);
            
            /* Calculate floating position from mouse offset */
            int float_x = scon->drag_window_start_x + (global_mouse_x - scon->drag_start_x);
            int float_y = scon->drag_window_start_y + (global_mouse_y - scon->drag_start_y);
            
            tizen_undock_sidebar(scon, float_x, float_y);
        } else {
            /* Drag didn't exceed threshold — snap sidebar back to docked position */
            tizen_update_ui_window_position(scon);
        }
    } else {
        /* Was floating — check if over a dockable zone */
        int ui_x, ui_y, ui_h;
        SDL_GetWindowPosition(scon->ui_window, &ui_x, &ui_y);
        SDL_GetWindowSize(scon->ui_window, NULL, &ui_h);
        
        TizenDockPosition zone = tizen_detect_dock_zone(scon, ui_x, ui_y, ui_h);
        
        if (zone != TIZEN_DOCK_NONE) {
            /* Re-dock the sidebar — snap to the right of the main window */
            tizen_dock_sidebar(scon, zone);
        } else {
            /* Save the current floating position */
            scon->recently_float_x = ui_x;
            scon->recently_float_y = ui_y;
        }
    }
    
    LOG_TRACE("[Dock] Drag end\n");
}

// =============================================================================
// Rubber Band (Drag Preview)
// =============================================================================

void tizen_show_rubber_band(struct sdl2_console *scon, int x, int y, int w, int h)
{
    if (!scon) return;
    
    if (!scon->rubber_band_window) {
        scon->rubber_band_window = SDL_CreateWindow(
            "rubber_band",
            x, y, w, h,
            SDL_WINDOW_BORDERLESS | SDL_WINDOW_SKIP_TASKBAR | 
            SDL_WINDOW_ALWAYS_ON_TOP | SDL_WINDOW_ALLOW_HIGHDPI
        );
        if (scon->rubber_band_window) {
            scon->rubber_band_renderer = SDL_CreateRenderer(scon->rubber_band_window, -1, 
                                                             SDL_RENDERER_ACCELERATED);
            SDL_SetWindowOpacity(scon->rubber_band_window, 0.3f);
        }
    } else {
        SDL_SetWindowPosition(scon->rubber_band_window, x, y);
        SDL_SetWindowSize(scon->rubber_band_window, w, h);
    }
    
    if (scon->rubber_band_renderer) {
        /* Draw dashed rectangle outline */
        SDL_SetRenderDrawColor(scon->rubber_band_renderer, 100, 100, 255, 255);
        SDL_RenderClear(scon->rubber_band_renderer);
        
        /* Draw dashed border */
        SDL_SetRenderDrawColor(scon->rubber_band_renderer, 50, 50, 200, 255);
        for (int i = 0; i < w; i += 6) {
            SDL_RenderDrawLine(scon->rubber_band_renderer, i, 0, i + 3, 0);
            SDL_RenderDrawLine(scon->rubber_band_renderer, i, h - 1, i + 3, h - 1);
        }
        for (int i = 0; i < h; i += 6) {
            SDL_RenderDrawLine(scon->rubber_band_renderer, 0, i, 0, i + 3);
            SDL_RenderDrawLine(scon->rubber_band_renderer, w - 1, i, w - 1, i + 3);
        }
        
        SDL_RenderPresent(scon->rubber_band_renderer);
    }
    
    if (scon->rubber_band_window) {
        SDL_ShowWindow(scon->rubber_band_window);
        SDL_RaiseWindow(scon->rubber_band_window);
    }
}

void tizen_hide_rubber_band(struct sdl2_console *scon)
{
    if (!scon) return;
    
    if (scon->rubber_band_renderer) {
        SDL_DestroyRenderer(scon->rubber_band_renderer);
        scon->rubber_band_renderer = NULL;
    }
    if (scon->rubber_band_window) {
        SDL_DestroyWindow(scon->rubber_band_window);
        scon->rubber_band_window = NULL;
    }
}

// =============================================================================
// Dock Zone Detection
// =============================================================================

TizenDockPosition tizen_detect_dock_zone(struct sdl2_console *scon, int sidebar_left_x, int sidebar_y, int sidebar_h)
{
    if (!scon || !scon->real_window) return TIZEN_DOCK_NONE;
    
    int main_x, main_y, main_w, main_h;
    SDL_GetWindowPosition(scon->real_window, &main_x, &main_y);
    SDL_GetWindowSize(scon->real_window, &main_w, &main_h);
    
    /* The right edge of the main window */
    int main_right = main_x + main_w;
    
    /* Check if the left edge of the sidebar is within TIZEN_DOCK_ZONE_DEPTH pixels
     * of the right edge of the main window */
    int distance = sidebar_left_x - main_right;
    if (distance < 0) distance = -distance;
    
    if (distance > TIZEN_DOCK_ZONE_DEPTH) {
        return TIZEN_DOCK_NONE;
    }
    
    /* Calculate overlap with each of the three vertical zones */
    int third_h = main_h / 3;
    
    /* Zone boundaries (screen coordinates) */
    int top_start = main_y;
    int top_end = main_y + third_h;
    int center_start = top_end;
    int center_end = center_start + third_h;
    int bottom_start = center_end;
    int bottom_end = main_y + main_h;
    
    /* Sidebar vertical range */
    int sb_top = sidebar_y;
    int sb_bottom = sidebar_y + sidebar_h;
    
    /* Calculate overlap area for each zone */
    int top_overlap = 0, center_overlap = 0, bottom_overlap = 0;
    
    if (sb_top < top_end && sb_bottom > top_start) {
        int overlap_start = sb_top > top_start ? sb_top : top_start;
        int overlap_end = sb_bottom < top_end ? sb_bottom : top_end;
        top_overlap = overlap_end - overlap_start;
    }
    if (sb_top < center_end && sb_bottom > center_start) {
        int overlap_start = sb_top > center_start ? sb_top : center_start;
        int overlap_end = sb_bottom < center_end ? sb_bottom : center_end;
        center_overlap = overlap_end - overlap_start;
    }
    if (sb_top < bottom_end && sb_bottom > bottom_start) {
        int overlap_start = sb_top > bottom_start ? sb_top : bottom_start;
        int overlap_end = sb_bottom < bottom_end ? sb_bottom : bottom_end;
        bottom_overlap = overlap_end - overlap_start;
    }
    
    /* Find the zone with the largest overlap */
    if (top_overlap <= 0 && center_overlap <= 0 && bottom_overlap <= 0) {
        return TIZEN_DOCK_NONE;
    }
    
    if (top_overlap >= center_overlap && top_overlap >= bottom_overlap) {
        return TIZEN_DOCK_RIGHT_TOP;
    } else if (center_overlap >= top_overlap && center_overlap >= bottom_overlap) {
        return TIZEN_DOCK_RIGHT_CENTER;
    } else {
        return TIZEN_DOCK_RIGHT_BOTTOM;
    }
}
