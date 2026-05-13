#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "ui/sdl2.h"
#ifdef CONFIG_SDL_IMAGE
#include <SDL_image.h>
#endif

// =============================================================================
// Constants
// =============================================================================

#define TOOLBAR_WIDTH 50
#define BUTTON_SIZE 40
#define BUTTON_SPACING 5

// Long press duration in milliseconds
#define LONG_PRESS_DURATION 3100

// Tizen default controller button names
#define TIZEN_BUTTON_POWER "Power"
#define TIZEN_BUTTON_VOLUME_UP "VolumeUp"
#define TIZEN_BUTTON_VOLUME_DOWN "VolumeDown"
#define TIZEN_BUTTON_ROTATE "Rotate"
#define TIZEN_BUTTON_SHELL "Shell"
#define TIZEN_BUTTON_CONTROL_PANNEL "Control Panel"
#define TIZEN_BUTTON_SCREENSHOT "Screen Shot"

// Note: Docking constants (TIZEN_DRAG_THRESHOLD, TIZEN_DOCK_ZONE_DEPTH) are defined in ui/sdl2.h

// =============================================================================
// Structures
// =============================================================================

// Button Information structure
typedef struct {
    // Parent form name
    char *form_name;

    // Attributes
    char *keyname;
    int keycode;
    int keycode_longpress;
    char *shortcut;
    char *tooltip;

    int region_left;
    int region_top;
    int region_width;
    int region_height;

    // Attributes indicators
    bool has_keycode;
    bool has_keycode_longpress;
    bool has_region;
} TizenButtonInfo;

// Button structure - contains both UI state and button information
typedef struct {
    // UI state
    SDL_Rect rect;
    SDL_Texture *texture;
    SDL_Texture *hover_texture;
    SDL_Texture *pressed_texture;
    SDL_Texture *current_texture;
    bool hovered;
    bool pressed;

    // Long press support
    bool has_long_press;           // Does this button support long press?
    Uint32 press_start_time;       // When button was pressed (SDL_GetTicks)
    bool long_press_triggered;     // Has long press event been sent?
    Uint32 long_press_duration;    // Duration to trigger long press (ms)

    // Button information parsed from XML file (owned by this struct)
    TizenButtonInfo info;
} TizenButton;

// Forward declaration for GPtrArray
typedef struct _GPtrArray GPtrArray;

// Controller skin information
typedef struct {
    char *controller_name;         // Controller form name (e.g., "Smart (2016)")
    char *normal_image;            // Path to normal state image
    char *pressed_image;           // Path to pressed state image
    TizenButton *buttons;          // Array of TizenButton (contains both UI state and info)
    int button_count;              // Number of buttons
    bool has_controller_image;     // true if normalImage exists
    
    // Image-based controller fields
    SDL_Texture *texture;          // Loaded normalImage texture
    SDL_Texture *pressed_texture;  // Loaded pressedImage texture
    int image_width;               // Image width
    int image_height;              // Image height
} TizenController;

// Docking position enumeration (defined in ui/sdl2.h)
// TizenDockPosition is already declared in ui/sdl2.h

// =============================================================================
// Controller State Accessors (controller.c)
// =============================================================================

// Get controller skin (returns NULL if not initialized)
TizenController* get_controller_skin(void);

// Convenience macros for accessing buttons
#define controller_buttons (get_controller_skin() ? get_controller_skin()->buttons : NULL)
#define controller_button_count (get_controller_skin() ? get_controller_skin()->button_count : 0)

// =============================================================================
// Controller Initialization/Cleanup (controller.c)
// =============================================================================

TizenButton* tizen_create_buttons(void);
void tizen_destroy_buttons(void);
void tizen_initialize_ui(struct sdl2_console *scon);

// =============================================================================
// Controller Debug Functions (controller.c)
// =============================================================================

void tizen_print_button_info(void);
void tizen_print_controller_skin_info(void);

// =============================================================================
// Button Texture Functions (controller.c)
// =============================================================================

bool tizen_load_controller_images(SDL_Renderer *renderer);
void tizen_load_button_textures(SDL_Renderer *renderer);

// =============================================================================
// Controller Selection Functions (controller.c)
// =============================================================================

/**
 * Read priority value from controller's info.ini file.
 * Returns -1 if file doesn't exist or priority not found.
 */
int tizen_read_controller_priority(const char *skin_path, const char *dir_name);

/**
 * Get list of available controller directories.
 * Returns array sorted by priority (descending), then alphabetically.
 * Caller must free with tizen_free_controller_list().
 */
char** tizen_get_available_controllers(const char *skin_path, int *count);

/**
 * Set controller by directory name.
 * Requires UI reload - destroys existing buttons and creates new ones.
 * Returns true on success, false on failure.
 */
bool tizen_set_controller(struct sdl2_console *scon, const char *dir_name);

/**
 * Get current controller directory name.
 * Returns NULL if no controller is selected.
 */
const char* tizen_get_current_controller(void);

/**
 * Free controller list returned by tizen_get_available_controllers().
 */
void tizen_free_controller_list(char **list, int count);

// Note: All tizen_* function declarations are in ui/sdl2.h
// This header only provides types, constants, and accessor functions

#endif /* CONTROLLER_H */
