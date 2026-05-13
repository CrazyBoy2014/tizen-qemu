/*
 * Controller - Global state, initialization, cleanup, and debug functions
 * 
 * This file manages the controller skin state and provides accessors for
 * buttons and button count via convenience macros.
 */

#include "qemu/osdep.h"
#include "ui/sdl2.h"
#include "tizen/src/ui/controller.h"
#include "tizen/src/util/ui_operations.h"
#include "tizen/src/emul_state.h"
#include "tizen/src/ui/xml_parser.h"
#include "tizen/src/ui/ui_common.h"
#include <glib.h>
#include <glib/gstdio.h>

#include "util/new_debug_ch.h"

DECLARE_DEBUG_CHANNEL(ui);

// =============================================================================
// Global State
// =============================================================================

static char *controller_dir_name = NULL;       // Dynamically selected controller directory
static TizenController *controller_skin = NULL; // Controller skin information
static bool tizen_ui_initialized = false;

#ifdef CONFIG_SDL_IMAGE
// Button icon paths - relative to the binary directory (emulator-v2/bin/)
static const char *button_icon_path = "../tizen/src/ui/resource/images/controller-skin";
#endif

// =============================================================================
// State Accessors
// =============================================================================

TizenController* get_controller_skin(void)
{
    return controller_skin;
}

// =============================================================================
// Controller Directory Discovery
// =============================================================================

/**
 * Find the default controller directory based on priority.
 * - Controllers with info.ini and priority: highest priority wins
 * - Controllers without priority: sorted alphabetically (last one wins as fallback)
 * Returns a newly allocated string that must be freed by the caller.
 */
static char* tizen_find_controller_dir(const char *skin_path)
{
    if (!skin_path) {
        return NULL;
    }
    
    int count = 0;
    char **controllers = tizen_get_available_controllers(skin_path, &count);
    
    if (!controllers || count == 0) {
        LOG_WARNING("No controller directories found\n");
        return NULL;
    }
    
    // The list is already sorted by priority (descending), then alphabetically
    // So the first one is the default
    char *result = g_strdup(controllers[0]);
    LOG_INFO("Selected default controller directory: %s (highest priority)\n", result);
    
    // Note: Don't free the controller list - it's cached for reuse
    
    return result;
}

// =============================================================================
// Initialization Functions
// =============================================================================

TizenButton* tizen_create_buttons(void)
{
    // Try to load buttons from XML
    const char *skin_path = get_emul_skin_path();
    
    if (skin_path) {
        // Find controller directory dynamically if not already set
        if (!controller_dir_name) {
            controller_dir_name = tizen_find_controller_dir(skin_path);
            if (!controller_dir_name) {
                LOG_WARNING("No controller directory found\n");
                return NULL;
            }
        }
        
        // Build path to layout.xml and its directory
        char *xml_path = g_strdup_printf("%s/controller/%s/layout.xml", skin_path, controller_dir_name);
        char *xml_dir = g_strdup_printf("%s/controller/%s", skin_path, controller_dir_name);
        
        // Parse controller XML to get skin info including images
        controller_skin = tizen_parse_controller_xml(xml_path, xml_dir);
        
        g_free(xml_path);
        g_free(xml_dir);
        
        if (!controller_skin) {
            LOG_WARNING("Failed to parse controller skin\n");
            return NULL;
        }
        
        // Get buttons from controller skin
        if (!controller_buttons || controller_button_count <= 0) {
            LOG_WARNING("No buttons found\n");
            return NULL;
        }
    } else {
        LOG_WARNING("No skin path available\n");
        return NULL;
    }

    // Log button count
    LOG_INFO("Using %d buttons from XML\n", controller_button_count);
    
    if (!controller_buttons) {
        LOG_WARNING("No buttons allocated\n");
        return NULL;
    }

    // Initialize UI state for each button
    for (int i = 0; i < controller_button_count; i++) {
        controller_buttons[i].hovered = false;
        controller_buttons[i].pressed = false;
        controller_buttons[i].texture = NULL;
        controller_buttons[i].hover_texture = NULL;
        controller_buttons[i].pressed_texture = NULL;
        controller_buttons[i].current_texture = NULL;
        
        // Initialize long press fields
        controller_buttons[i].has_long_press = false;
        controller_buttons[i].press_start_time = 0;
        controller_buttons[i].long_press_triggered = false;
        controller_buttons[i].long_press_duration = LONG_PRESS_DURATION;
    }
    
    // Initializations using parsed information
    for (int i = 0; i < controller_button_count; i++) {
        controller_buttons[i].has_long_press = controller_buttons[i].info.has_keycode_longpress;

        // Enable long press for specific buttons
        if (g_ascii_strcasecmp(controller_buttons[i].info.keyname, TIZEN_BUTTON_POWER) == 0
            || g_ascii_strcasecmp(controller_buttons[i].info.keyname, TIZEN_BUTTON_VOLUME_UP) == 0
            || g_ascii_strcasecmp(controller_buttons[i].info.keyname, TIZEN_BUTTON_VOLUME_DOWN) == 0) {
            controller_buttons[i].has_long_press = true;
        }
        
        // For image-based controllers, set button rect from region values
        if (controller_skin->has_controller_image && controller_buttons[i].info.has_region) {
            controller_buttons[i].rect.x = controller_buttons[i].info.region_left;
            controller_buttons[i].rect.y = controller_buttons[i].info.region_top;
            controller_buttons[i].rect.w = controller_buttons[i].info.region_width;
            controller_buttons[i].rect.h = controller_buttons[i].info.region_height;
        }
    }
    
    return controller_buttons;
}

void tizen_destroy_buttons(void)
{
    if (controller_skin) {
        // Destroy button textures
        if (controller_buttons) {
            for (int i = 0; i < controller_button_count; i++) {
                if (controller_buttons[i].texture) {
                    SDL_DestroyTexture(controller_buttons[i].texture);
                }
                if (controller_buttons[i].hover_texture) {
                    SDL_DestroyTexture(controller_buttons[i].hover_texture);
                }
                if (controller_buttons[i].pressed_texture) {
                    SDL_DestroyTexture(controller_buttons[i].pressed_texture);
                }
            }
        }
        
        // Destroy controller image textures
        if (controller_skin->texture) {
            SDL_DestroyTexture(controller_skin->texture);
            controller_skin->texture = NULL;
        }
        if (controller_skin->pressed_texture) {
            SDL_DestroyTexture(controller_skin->pressed_texture);
            controller_skin->pressed_texture = NULL;
        }
        
        // Free the entire controller skin (includes buttons)
        tizen_free_controller_info(controller_skin);
        controller_skin = NULL;
    }
    
    // Note: Don't free controller_dir_name here - it's managed separately
    // tizen_set_controller() sets it before calling this function
    tizen_ui_initialized = false;
}

void tizen_initialize_ui(struct sdl2_console *scon)
{
    if (tizen_ui_initialized) {
        return; // UI already initialized
    }
    
    // Create buttons if not already created
    if (!controller_buttons) {
        tizen_create_buttons();
        tizen_print_controller_skin_info();
        if (controller_buttons) {
            tizen_load_button_textures(scon->real_renderer);
        }
    }
    
    tizen_ui_initialized = true;
}

// =============================================================================
// Texture Loading
// =============================================================================

bool tizen_load_controller_images(SDL_Renderer *renderer)
{
    if (!controller_skin || !controller_skin->has_controller_image) {
        return false;
    }
    
    if (!renderer) {
        return false;
    }

    #ifdef CONFIG_SDL_IMAGE
    // Load normalImage
    if (controller_skin->normal_image) {
        SDL_Surface *surface = IMG_Load(controller_skin->normal_image);
        if (surface) {
            controller_skin->texture = SDL_CreateTextureFromSurface(renderer, surface);
            controller_skin->image_width = surface->w;
            controller_skin->image_height = surface->h;
            SDL_FreeSurface(surface);
            
            if (controller_skin->texture) {
                LOG_INFO("Loaded controller normalImage: %s (%dx%d)\n", 
                         controller_skin->normal_image, 
                         controller_skin->image_width, 
                         controller_skin->image_height);
            } else {
                LOG_WARNING("Failed to create texture from normalImage: %s\n", 
                           controller_skin->normal_image);
            }
        } else {
            LOG_WARNING("Failed to load normalImage: %s\n", controller_skin->normal_image);
        }
    }
    
    // Load pressedImage
    if (controller_skin->pressed_image) {
        SDL_Surface *surface = IMG_Load(controller_skin->pressed_image);
        if (surface) {
            controller_skin->pressed_texture = SDL_CreateTextureFromSurface(renderer, surface);
            SDL_FreeSurface(surface);
            
            if (controller_skin->pressed_texture) {
                LOG_INFO("Loaded controller pressedImage: %s\n", controller_skin->pressed_image);
            } else {
                LOG_WARNING("Failed to create texture from pressedImage: %s\n", 
                           controller_skin->pressed_image);
            }
        } else {
            LOG_WARNING("Failed to load pressedImage: %s\n", controller_skin->pressed_image);
        }
    }
    #endif
    
    return controller_skin->texture != NULL;
}

void tizen_load_button_textures(SDL_Renderer *renderer)
{
    if (!renderer || !controller_buttons) {
        return;
    }
    
    // For image-based controllers, load controller images instead of button textures
    if (controller_skin && controller_skin->has_controller_image) {
        tizen_load_controller_images(renderer);
        return;
    }

    for (int i = 0; i < controller_button_count; i++) {
        // Load textures using the utility function that resolves paths based on binary location
        #ifdef CONFIG_SDL_IMAGE
        const char *keyname = controller_buttons[i].info.keyname;
        const char *normal_icon_path = g_strdup_printf("%s/%s_normal.png", button_icon_path, keyname);
        const char *hover_icon_path = g_strdup_printf("%s/%s_hover.png", button_icon_path, keyname);
        const char *pressed_icon_path = g_strdup_printf("%s/%s_pushed.png", button_icon_path, keyname);

        controller_buttons[i].texture = ui_load_texture(renderer, normal_icon_path);
        controller_buttons[i].hover_texture = ui_load_texture(renderer, hover_icon_path);
        controller_buttons[i].pressed_texture = ui_load_texture(renderer, pressed_icon_path);
        
        // Log if textures failed to load
        if (!controller_buttons[i].texture) {
            LOG_TRACE("CONTROLLER: Failed to load texture for button %s: %s\n", 
                     keyname, normal_icon_path);
        }
        #endif
        
        // Set current texture to normal
        controller_buttons[i].current_texture = controller_buttons[i].texture;
    }
}

// =============================================================================
// Debug Functions
// =============================================================================

void tizen_print_button_info(void)
{
    if (!controller_buttons || controller_button_count == 0) {
        LOG_INFO("No buttons available\n");
        return;
    }
    
    LOG_INFO("=== Tizen Button Information ===\n");
    LOG_INFO("Total buttons: %d\n", controller_button_count);
    
    for (int i = 0; i < controller_button_count; i++) {
        TizenButton *button = &controller_buttons[i];
        TizenButtonInfo *info = &button->info;
        LOG_INFO("Button %d:\n", i);
        LOG_INFO("  Rect: x=%d, y=%d, w=%d, h=%d\n", 
                 button->rect.x, button->rect.y, button->rect.w, button->rect.h);
        LOG_INFO("  Hovered: %s, Pressed: %s\n", 
                 button->hovered ? "true" : "false", button->pressed ? "true" : "false");
        LOG_INFO("  Long press: %s (duration: %u ms)\n", 
                 button->has_long_press ? "enabled" : "disabled", button->long_press_duration);
        LOG_INFO("  Button Info:\n");
        LOG_INFO("    Form name: %s\n", info->form_name ? info->form_name : "NULL");
        LOG_INFO("    Key name: %s\n", info->keyname ? info->keyname : "NULL");
        LOG_INFO("    Keycode: %d (has: %s)\n", info->keycode, info->has_keycode ? "true" : "false");
        LOG_INFO("    Keycode longpress: %d (has: %s)\n", info->keycode_longpress, info->has_keycode_longpress ? "true" : "false");
        LOG_INFO("    Shortcut: %s\n", info->shortcut ? info->shortcut : "NULL");
        LOG_INFO("    Tooltip: %s\n", info->tooltip ? info->tooltip : "NULL");
        LOG_INFO("    Region: left=%d, top=%d, width=%d, height=%d (has: %s)\n",
                 info->region_left, info->region_top, info->region_width, info->region_height,
                 info->has_region ? "true" : "false");
        LOG_INFO("\n");
    }
    LOG_INFO("================================\n");
}

void tizen_print_controller_skin_info(void)
{
    if (!controller_skin) {
        LOG_INFO("No controller skin available\n");
        tizen_print_button_info();
        return;
    }
    
    LOG_INFO("=== Tizen Controller Skin Information ===\n");
    LOG_INFO("Controller name: %s\n", 
             controller_skin->controller_name ? controller_skin->controller_name : "NULL");
    LOG_INFO("Normal image: %s\n", 
             controller_skin->normal_image ? controller_skin->normal_image : "None");
    LOG_INFO("Pressed image: %s\n", 
             controller_skin->pressed_image ? controller_skin->pressed_image : "None");
    LOG_INFO("Has controller image: %s\n", 
             controller_skin->has_controller_image ? "true" : "false");
    LOG_INFO("Button count: %d\n", 
             controller_button_count);
    LOG_INFO("==========================================\n");
    
    // Also print button info
    tizen_print_button_info();
}

// =============================================================================
// Controller Selection Functions
// =============================================================================

int tizen_read_controller_priority(const char *skin_path, const char *dir_name)
{
    if (!skin_path || !dir_name) {
        return -1;
    }
    
    char *ini_path = g_strdup_printf("%s/controller/%s/info.ini", skin_path, dir_name);
    int priority = -1;
    
    // Read file directly (info.ini has no section header, GKeyFile requires sections)
    gchar *contents = NULL;
    gsize length = 0;
    GError *error = NULL;
    
    if (g_file_get_contents(ini_path, &contents, &length, &error)) {
        // Parse "priority=N" format
        gchar **lines = g_strsplit(contents, "\n", -1);
        for (int i = 0; lines[i] != NULL; i++) {
            gchar *line = g_strstrip(lines[i]);
            if (g_str_has_prefix(line, "priority=")) {
                gchar *value = line + 9;  // Skip "priority="
                priority = atoi(value);
                LOG_TRACE("Read priority %d from %s\n", priority, ini_path);
                break;
            }
        }
        g_strfreev(lines);
        g_free(contents);
    } else {
        if (error) {
            LOG_TRACE("Failed to read %s: %s\n", ini_path, error->message);
            g_error_free(error);
        }
    }
    
    g_free(ini_path);
    return priority;
}

// Structure for sorting controllers
typedef struct {
    char *name;
    int priority;
} ControllerInfo;

// Cached controller list (to avoid repeated disk I/O)
static char **g_cached_controller_list = NULL;
static int g_cached_controller_count = 0;

// Comparison function for sorting controllers (priority ascending, then alphabetically)
static int compare_controllers(gconstpointer a, gconstpointer b)
{
    const ControllerInfo *ca = (const ControllerInfo *)a;
    const ControllerInfo *cb = (const ControllerInfo *)b;
    
    // First compare by priority (lower priority value first = higher importance)
    if (ca->priority != cb->priority) {
        // Handle -1 (no priority) - put them at the end
        if (ca->priority == -1) return 1;
        if (cb->priority == -1) return -1;
        return ca->priority - cb->priority;  // Ascending order (lower value = higher priority)
    }
    
    // If same priority, sort alphabetically
    return g_ascii_strcasecmp(ca->name, cb->name);
}

char** tizen_get_available_controllers(const char *skin_path, int *count)
{
    if (!skin_path || !count) {
        *count = 0;
        return NULL;
    }
    
    // Return cached list if available
    if (g_cached_controller_list && g_cached_controller_count > 0) {
        *count = g_cached_controller_count;
        return g_cached_controller_list;
    }
    
    char *controller_path = g_strdup_printf("%s/controller", skin_path);
    GDir *dir = g_dir_open(controller_path, 0, NULL);
    
    if (!dir) {
        LOG_WARNING("Failed to open controller directory: %s\n", controller_path);
        g_free(controller_path);
        *count = 0;
        return NULL;
    }
    
    // Collect controller info
    GArray *controllers = g_array_new(FALSE, FALSE, sizeof(ControllerInfo));
    const char *name;
    
    while ((name = g_dir_read_name(dir)) != NULL) {
        char *full_path = g_strdup_printf("%s/%s", controller_path, name);
        if (g_file_test(full_path, G_FILE_TEST_IS_DIR)) {
            ControllerInfo info;
            info.name = g_strdup(name);
            info.priority = tizen_read_controller_priority(skin_path, name);
            g_array_append_val(controllers, info);
            LOG_TRACE("Found controller: %s (priority: %d)\n", name, info.priority);
        }
        g_free(full_path);
    }
    
    g_dir_close(dir);
    g_free(controller_path);
    
    // Sort controllers
    g_array_sort(controllers, compare_controllers);
    
    // Create result array and cache it
    int num_controllers = controllers->len;
    char **result = g_new0(char*, num_controllers + 1);
    
    for (int i = 0; i < num_controllers; i++) {
        ControllerInfo *info = &g_array_index(controllers, ControllerInfo, i);
        result[i] = info->name;
        LOG_TRACE("Controller %d: %s (priority: %d)\n", i, info->name, info->priority);
    }
    result[num_controllers] = NULL;
    
    *count = num_controllers;
    
    // Free the array structure but not the strings (they're now in result)
    g_array_free(controllers, FALSE);
    
    // Cache the result
    g_cached_controller_list = result;
    g_cached_controller_count = num_controllers;
    
    return result;
}

void tizen_free_controller_list(char **list, int count)
{
    if (!list) return;
    
    for (int i = 0; i < count; i++) {
        g_free(list[i]);
    }
    g_free(list);
}

const char* tizen_get_current_controller(void)
{
    return controller_dir_name;
}

bool tizen_set_controller(struct sdl2_console *scon, const char *dir_name)
{
    if (!dir_name) {
        LOG_WARNING("Cannot set controller: dir_name is NULL\n");
        return false;
    }
    
    LOG_INFO("Changing controller to: %s\n", dir_name);
    
    // Store the new controller directory name
    g_free(controller_dir_name);
    controller_dir_name = g_strdup(dir_name);
    
    // Destroy existing buttons and skin
    tizen_destroy_buttons();
    
    // Recreate buttons with new controller
    if (!tizen_create_buttons()) {
        LOG_WARNING("Failed to create buttons for controller: %s\n", dir_name);
        return false;
    }
    
    // Reload textures if renderer exists
    if (scon && scon->ui_renderer && controller_buttons) {
        tizen_load_button_textures(scon->ui_renderer);
    }
    
    // Update window size and position
    if (scon && scon->ui_window_initialized && scon->ui_window) {
        // Get new window dimensions
        int new_width = TOOLBAR_WIDTH;
        int new_height = scon->original_surface_height;
        
        TizenController *skin = get_controller_skin();
        if (skin && skin->has_controller_image && skin->image_width > 0) {
            new_width = skin->image_width;
            new_height = skin->image_height;
        }
        
        // Resize and reposition the window
        if (scon->dock_position != TIZEN_DOCK_NONE) {
            tizen_update_ui_window_position(scon);
        } else {
            SDL_SetWindowSize(scon->ui_window, new_width, new_height);
        }
        
        // Redraw
        tizen_draw_ui_sidebar(scon);
    }
    
    LOG_INFO("Controller changed successfully to: %s\n", dir_name);
    tizen_print_controller_skin_info();
    
    return true;
}
