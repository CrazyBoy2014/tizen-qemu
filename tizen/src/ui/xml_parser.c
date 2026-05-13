#include "xml_parser.h"
#include "util/new_debug_ch.h"
#include "glib.h"
#include "glib/gstdio.h"
#include <string.h>

#include "tizen/src/ui/ui_common.h"

DECLARE_DEBUG_CHANNEL(ui);

// Temporary structure for parsing button info (internal use only)
typedef struct {
    char *form_name;
    char *keyname;
    int keycode;
    int keycode_longpress;
    char *shortcut;
    char *tooltip;
    int region_left;
    int region_top;
    int region_width;
    int region_height;
    bool has_keycode;
    bool has_keycode_longpress;
    bool has_region;
} TempButtonInfo;

typedef struct {
    GPtrArray *temp_buttons;        // Array of TempButtonInfo* (temporary)
    TempButtonInfo *current_button;
    char *current_element;
    char *current_text;
    char *current_form_name;
    
    // For controller parsing
    TizenController *controller_info;
    char *xml_dir;
} TizenXmlParserContext;


static void tizen_xml_start_element(GMarkupParseContext *context,
                                   const gchar *element_name,
                                   const gchar **attribute_names,
                                   const gchar **attribute_values,
                                   gpointer user_data,
                                   GError **error)
{
    TizenXmlParserContext *parser_ctx = (TizenXmlParserContext *)user_data;
    
    g_free(parser_ctx->current_element);
    parser_ctx->current_element = g_strdup(element_name);
    
    if (g_ascii_strcasecmp(element_name, "form") == 0) {
        // Get form name attribute
        for (int i = 0; attribute_names[i]; i++) {
            if (g_ascii_strcasecmp(attribute_names[i], "name") == 0) {
                g_free(parser_ctx->current_form_name);
                parser_ctx->current_form_name = g_strdup(attribute_values[i]);
                
                // Set controller name
                if (parser_ctx->controller_info && !parser_ctx->controller_info->controller_name) {
                    parser_ctx->controller_info->controller_name = g_strdup(attribute_values[i]);
                }
                break;
            }
        }
    } else if (g_ascii_strcasecmp(element_name, "key") == 0) {
        parser_ctx->current_button = g_new0(TempButtonInfo, 1);
        if (parser_ctx->current_button) {
            parser_ctx->current_button->form_name = g_strdup(parser_ctx->current_form_name);
            // Get key name attribute
            for (int i = 0; attribute_names[i]; i++) {
                if (g_ascii_strcasecmp(attribute_names[i], "name") == 0) {
                    parser_ctx->current_button->keyname = g_strdup(attribute_values[i]);
                    break;
                }
            }
        }
    } else if (g_ascii_strcasecmp(element_name, "region") == 0 && parser_ctx->current_button) {
        // Parse region attributes
        for (int i = 0; attribute_names[i]; i++) {
            if (g_ascii_strcasecmp(attribute_names[i], "left") == 0) {
                parser_ctx->current_button->region_left = atoi(attribute_values[i]);
                parser_ctx->current_button->has_region = TRUE;
            } else if (g_ascii_strcasecmp(attribute_names[i], "top") == 0) {
                parser_ctx->current_button->region_top = atoi(attribute_values[i]);
                parser_ctx->current_button->has_region = TRUE;
            } else if (g_ascii_strcasecmp(attribute_names[i], "width") == 0) {
                parser_ctx->current_button->region_width = atoi(attribute_values[i]);
                parser_ctx->current_button->has_region = TRUE;
            } else if (g_ascii_strcasecmp(attribute_names[i], "height") == 0) {
                parser_ctx->current_button->region_height = atoi(attribute_values[i]);
                parser_ctx->current_button->has_region = TRUE;
            }
        }
    } else if (g_ascii_strcasecmp(element_name, "keycode") == 0 && parser_ctx->current_button) {
        // Parse keycode attributes
        for (int i = 0; attribute_names[i]; i++) {
            if (g_ascii_strcasecmp(attribute_names[i], "longPress") == 0) {
                parser_ctx->current_button->keycode_longpress = atoi(attribute_values[i]);
                parser_ctx->current_button->has_keycode_longpress = TRUE;
                break;
            }
        }
    }
}

static void tizen_xml_end_element(GMarkupParseContext *context,
                                 const gchar *element_name,
                                 gpointer user_data,
                                 GError **error)
{
    TizenXmlParserContext *parser_ctx = (TizenXmlParserContext *)user_data;
    
    if (g_ascii_strcasecmp(element_name, "key") == 0) {
        if (parser_ctx->current_button) {
            g_ptr_array_add(parser_ctx->temp_buttons, parser_ctx->current_button);
        }
        parser_ctx->current_button = NULL;
    } else if (g_ascii_strcasecmp(element_name, "form") == 0) {
        g_free(parser_ctx->current_form_name);
        parser_ctx->current_form_name = NULL;
    }
    
    g_free(parser_ctx->current_element);
    parser_ctx->current_element = NULL;
    g_free(parser_ctx->current_text);
    parser_ctx->current_text = NULL;
}

static void tizen_xml_text(GMarkupParseContext *context,
                          const gchar *text,
                          gsize text_len,
                          gpointer user_data,
                          GError **error)
{
    TizenXmlParserContext *parser_ctx = (TizenXmlParserContext *)user_data;
    
    if (!text || text_len == 0) {
        return;
    }
    
    // Trim whitespace
    gboolean has_non_whitespace = FALSE;
    for (gsize i = 0; i < text_len; i++) {
        if (!g_ascii_isspace(text[i])) {
            has_non_whitespace = TRUE;
            break;
        }
    }
    
    if (!has_non_whitespace) {
        return;
    }
    
    g_free(parser_ctx->current_text);
    parser_ctx->current_text = g_strndup(text, text_len);
    
    // Handle controller-level elements (normalImage, pressedImage)
    if (parser_ctx->controller_info && parser_ctx->current_element) {
        if (g_ascii_strcasecmp(parser_ctx->current_element, "normalImage") == 0) {
            // Build full path to the image
            if (parser_ctx->xml_dir) {
                parser_ctx->controller_info->normal_image = 
                    g_build_filename(parser_ctx->xml_dir, parser_ctx->current_text, NULL);
            } else {
                parser_ctx->controller_info->normal_image = g_strdup(parser_ctx->current_text);
            }
            parser_ctx->controller_info->has_controller_image = TRUE;
            LOG_INFO("Parsed normalImage: %s\n", parser_ctx->controller_info->normal_image);
            return;
        } else if (g_ascii_strcasecmp(parser_ctx->current_element, "pressedImage") == 0) {
            // Build full path to the image
            if (parser_ctx->xml_dir) {
                parser_ctx->controller_info->pressed_image = 
                    g_build_filename(parser_ctx->xml_dir, parser_ctx->current_text, NULL);
            } else {
                parser_ctx->controller_info->pressed_image = g_strdup(parser_ctx->current_text);
            }
            LOG_INFO("Parsed pressedImage: %s\n", parser_ctx->controller_info->pressed_image);
            return;
        }
    }
    
    if (!parser_ctx->current_element || !parser_ctx->current_button) {
        return;
    }
    
    if (g_ascii_strcasecmp(parser_ctx->current_element, "keycode") == 0) {
        parser_ctx->current_button->keycode = atoi(parser_ctx->current_text);
        parser_ctx->current_button->has_keycode = TRUE;
    } else if (g_ascii_strcasecmp(parser_ctx->current_element, "keycode_longpress") == 0) {
        parser_ctx->current_button->keycode_longpress = atoi(parser_ctx->current_text);
        parser_ctx->current_button->has_keycode_longpress = TRUE;
    } else if (g_ascii_strcasecmp(parser_ctx->current_element, "shortcut") == 0) {
        parser_ctx->current_button->shortcut = g_strdup(parser_ctx->current_text);
    } else if (g_ascii_strcasecmp(parser_ctx->current_element, "tooltip") == 0) {
        parser_ctx->current_button->tooltip = g_strdup(parser_ctx->current_text);
    } else if (g_ascii_strcasecmp(parser_ctx->current_element, "left") == 0) {
        parser_ctx->current_button->region_left = atoi(parser_ctx->current_text);
        parser_ctx->current_button->has_region = TRUE;
    } else if (g_ascii_strcasecmp(parser_ctx->current_element, "top") == 0) {
        parser_ctx->current_button->region_top = atoi(parser_ctx->current_text);
        parser_ctx->current_button->has_region = TRUE;
    } else if (g_ascii_strcasecmp(parser_ctx->current_element, "width") == 0) {
        parser_ctx->current_button->region_width = atoi(parser_ctx->current_text);
        parser_ctx->current_button->has_region = TRUE;
    } else if (g_ascii_strcasecmp(parser_ctx->current_element, "height") == 0) {
        parser_ctx->current_button->region_height = atoi(parser_ctx->current_text);
        parser_ctx->current_button->has_region = TRUE;
    }
}

// Free temporary button info
static void tizen_free_temp_button_info(gpointer data)
{
    TempButtonInfo *info = (TempButtonInfo *)data;
    if (info) {
        g_free(info->form_name);
        g_free(info->keyname);
        g_free(info->shortcut);
        g_free(info->tooltip);
        g_free(info);
    }
}

// Move temporary button info to TizenButtonInfo (transfers ownership of strings)
static void tizen_move_to_button_info(TizenButtonInfo *dest, TempButtonInfo *src)
{
    // Move strings (transfer ownership, don't duplicate)
    dest->form_name = src->form_name;
    dest->keyname = src->keyname;
    dest->shortcut = src->shortcut;
    dest->tooltip = src->tooltip;
    
    // Copy scalar values
    dest->keycode = src->keycode;
    dest->keycode_longpress = src->keycode_longpress;
    dest->region_left = src->region_left;
    dest->region_top = src->region_top;
    dest->region_width = src->region_width;
    dest->region_height = src->region_height;
    dest->has_keycode = src->has_keycode;
    dest->has_keycode_longpress = src->has_keycode_longpress;
    dest->has_region = src->has_region;
    
    // Clear source pointers to prevent double-free
    src->form_name = NULL;
    src->keyname = NULL;
    src->shortcut = NULL;
    src->tooltip = NULL;
}

TizenController* tizen_parse_controller_xml(const char *xml_path, const char *xml_dir)
{
    if (!xml_path || !g_file_test(xml_path, G_FILE_TEST_EXISTS)) {
        LOG_WARNING("XML file not found: %s\n", xml_path ? xml_path : "NULL");
        return NULL;
    }
    
    // Check if file is readable
    if (g_access(xml_path, R_OK) != 0) {
        LOG_WARNING("XML file not readable: %s\n", xml_path);
        return NULL;
    }
    
    // Read file content
    char *content = NULL;
    gsize length = 0;
    GError *error = NULL;
    
    if (!g_file_get_contents(xml_path, &content, &length, &error)) {
        LOG_WARNING("Failed to read XML file '%s': %s\n", xml_path, error->message);
        g_error_free(error);
        return NULL;
    }
    
    // Initialize controller info
    TizenController *controller_info = g_new0(TizenController, 1);
    if (!controller_info) {
        LOG_WARNING("Failed to allocate TizenController\n");
        g_free(content);
        return NULL;
    }
    
    // Initialize parser context with temporary button array
    TizenXmlParserContext parser_ctx = {0};
    parser_ctx.temp_buttons = g_ptr_array_new_with_free_func(tizen_free_temp_button_info);
    parser_ctx.current_form_name = g_strdup("Unknown");
    parser_ctx.controller_info = controller_info;
    parser_ctx.xml_dir = xml_dir ? g_strdup(xml_dir) : NULL;
    
    // Setup GMarkup parser
    GMarkupParser parser = {
        .start_element = tizen_xml_start_element,
        .end_element = tizen_xml_end_element,
        .text = tizen_xml_text,
        .passthrough = NULL,
        .error = NULL
    };
    
    GMarkupParseContext *parse_context = g_markup_parse_context_new(
        &parser, 0, &parser_ctx, NULL);
    
    // Parse XML
    if (!g_markup_parse_context_parse(parse_context, content, length, &error)) {
        LOG_WARNING("Failed to parse XML: %s\n", error->message);
        g_error_free(error);
        g_markup_parse_context_free(parse_context);
        g_free(content);
        g_ptr_array_free(parser_ctx.temp_buttons, TRUE);
        g_free(parser_ctx.current_form_name);
        g_free(parser_ctx.current_element);
        g_free(parser_ctx.current_text);
        g_free(parser_ctx.xml_dir);
        tizen_free_controller_info(controller_info);
        return NULL;
    }
    
    if (!g_markup_parse_context_end_parse(parse_context, &error)) {
        LOG_WARNING("Failed to end XML parsing: %s\n", error->message);
        g_error_free(error);
        g_markup_parse_context_free(parse_context);
        g_free(content);
        g_ptr_array_free(parser_ctx.temp_buttons, TRUE);
        g_free(parser_ctx.current_form_name);
        g_free(parser_ctx.current_element);
        g_free(parser_ctx.current_text);
        g_free(parser_ctx.xml_dir);
        tizen_free_controller_info(controller_info);
        return NULL;
    }
    
    // Allocate TizenButton array and move data
    int button_count = parser_ctx.temp_buttons->len;
    controller_info->buttons = (TizenButton*)calloc(button_count, sizeof(TizenButton));
    controller_info->button_count = button_count;
    
    if (!controller_info->buttons) {
        LOG_WARNING("Failed to allocate TizenButton array\n");
        g_markup_parse_context_free(parse_context);
        g_free(content);
        g_ptr_array_free(parser_ctx.temp_buttons, TRUE);
        g_free(parser_ctx.current_form_name);
        g_free(parser_ctx.current_element);
        g_free(parser_ctx.current_text);
        g_free(parser_ctx.xml_dir);
        tizen_free_controller_info(controller_info);
        return NULL;
    }
    
    // Move temp button info to TizenButton.info (transfers string ownership)
    for (int i = 0; i < button_count; i++) {
        TempButtonInfo *temp = g_ptr_array_index(parser_ctx.temp_buttons, i);
        tizen_move_to_button_info(&controller_info->buttons[i].info, temp);
    }
    
    g_markup_parse_context_free(parse_context);
    g_free(content);
    g_ptr_array_free(parser_ctx.temp_buttons, TRUE);  // Frees temp structs (strings already moved)
    g_free(parser_ctx.current_form_name);
    g_free(parser_ctx.current_element);
    g_free(parser_ctx.current_text);
    g_free(parser_ctx.xml_dir);
    
    LOG_INFO("Successfully parsed controller XML: %s\n", xml_path);
    LOG_INFO("  Controller name: %s\n", controller_info->controller_name ? controller_info->controller_name : "Unknown");
    LOG_INFO("  Normal image: %s\n", controller_info->normal_image ? controller_info->normal_image : "None");
    LOG_INFO("  Pressed image: %s\n", controller_info->pressed_image ? controller_info->pressed_image : "None");
    LOG_INFO("  Has controller image: %s\n", controller_info->has_controller_image ? "true" : "false");
    LOG_INFO("  Button count: %d\n", controller_info->button_count);
    
    return controller_info;
}

void tizen_free_button_info(TizenButtonInfo *info)
{
    if (info) {
        g_free(info->form_name);
        g_free(info->keyname);
        g_free(info->shortcut);
        g_free(info->tooltip);
    }
}

void tizen_free_controller_info(TizenController *info)
{
    if (info) {
        g_free(info->controller_name);
        g_free(info->normal_image);
        g_free(info->pressed_image);
        if (info->buttons) {
            // Free button info strings
            for (int i = 0; i < info->button_count; i++) {
                tizen_free_button_info(&info->buttons[i].info);
            }
            free(info->buttons);
        }
        g_free(info);
    }
}