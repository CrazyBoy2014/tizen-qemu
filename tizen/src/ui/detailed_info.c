/*
 * Tizen QEMU Detailed Info Window Implementation
 * 
 * Shows VM configuration information in a scrollable table format
 */

#include "qemu/osdep.h"
#include "qemu/module.h"
#include "ui/sdl2.h"
#include "ui_common.h"
#include "sysemu/sysemu.h"
#include "emulator.h"

#ifdef CONFIG_SDL_TTF
#include <SDL2/SDL_ttf.h>
#endif

/* =============================================================================
 * Info Row Structure
 * ============================================================================= */

typedef struct {
    const char *feature;
    char value[512];
} InfoRow;

/* =============================================================================
 * Variable Expansion
 * ============================================================================= */

static char *expand_variables(const char *input, const char *vms_path, 
                              const char *vm_name, const char *image_arch)
{
    if (!input || !strchr(input, '$')) {
        return g_strdup(input);
    }
    
    char *result = g_strdup(input);
    char *pos;
    
    while ((pos = strstr(result, "${vms_path}")) != NULL) {
        char *new_result = g_malloc(strlen(result) + strlen(vms_path) + 1);
        int prefix_len = pos - result;
        strncpy(new_result, result, prefix_len);
        new_result[prefix_len] = '\0';
        strcat(new_result, vms_path);
        strcat(new_result, pos + 11);
        g_free(result);
        result = new_result;
    }
    
    while ((pos = strstr(result, "${vm_name}")) != NULL) {
        char *new_result = g_malloc(strlen(result) + strlen(vm_name) + 1);
        int prefix_len = pos - result;
        strncpy(new_result, result, prefix_len);
        new_result[prefix_len] = '\0';
        strcat(new_result, vm_name);
        strcat(new_result, pos + 10);
        g_free(result);
        result = new_result;
    }
    
    while ((pos = strstr(result, "${image_arch}")) != NULL) {
        char *new_result = g_malloc(strlen(result) + strlen(image_arch) + 1);
        int prefix_len = pos - result;
        strncpy(new_result, result, prefix_len);
        new_result[prefix_len] = '\0';
        strcat(new_result, image_arch);
        strcat(new_result, pos + 13);
        g_free(result);
        result = new_result;
    }
    
    return result;
}

/* =============================================================================
 * Config Parsing
 * ============================================================================= */

void tizen_parse_vm_config(struct sdl2_console *scon, const char *config_path)
{
    FILE *fp = fopen(config_path, "r");
    if (!fp) {
        fprintf(stderr, "Could not open config file: %s\n", config_path);
        return;
    }
    
    char line[1024];
    char vms_path[512] = "";
    char vm_name[128] = "";
    char image_arch[64] = "";
    
    /* Initialize defaults */
    scon->vm_name = g_strdup("N/A");
    scon->skin_name = g_strdup("N/A");
    scon->cpu_arch = g_strdup("N/A");
    scon->ram_size = 0;
    scon->display_resolution = g_strdup("N/A");
    scon->display_density = 0;
    scon->network_type = g_strdup("NAT");
    scon->cpu_virtualization = false;
    scon->gpu_virtualization = false;
    scon->platform_image_version = g_strdup("N/A");
    scon->platform_image_file = g_strdup("N/A");
    scon->kernel_log_file = g_strdup("N/A");
    scon->emulator_log_file = g_strdup("N/A");
    scon->platform_version = g_strdup("N/A");
    scon->process_num = 0;
    scon->kernel_path = g_strdup("N/A");
    
    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '[') continue;
        
        char key[128], value[512];
        if (sscanf(line, "%[^=]=%[^\n]", key, value) == 2) {
            /* Trim whitespace */
            char *k = key;
            while (*k == ' ' || *k == '\t') k++;
            char *k_end = k + strlen(k) - 1;
            while (k_end > k && (*k_end == ' ' || *k_end == '\t')) *k_end-- = '\0';
            
            char *v = value;
            while (*v == ' ' || *v == '\t') v++;
            char *v_end = v + strlen(v) - 1;
            while (v_end > v && (*v_end == ' ' || *v_end == '\t' || *v_end == '"')) *v_end-- = '\0';
            if (*v == '"') v++;
            
            if (strcmp(k, "vm_name") == 0) {
                g_free(scon->vm_name);
                scon->vm_name = g_strdup(v);
                strcpy(vm_name, v);
            } else if (strcmp(k, "vms_path") == 0) {
                strcpy(vms_path, v);
            } else if (strcmp(k, "skin_path") == 0) {
                char *last_slash = strrchr(v, '/');
                g_free(scon->skin_name);
                scon->skin_name = last_slash ? g_strdup(last_slash + 1) : g_strdup(v);
            } else if (strcmp(k, "image_arch") == 0) {
                g_free(scon->cpu_arch);
                scon->cpu_arch = strstr(v, "64") ? g_strdup("x86_64 (64-bit)") : g_strdup("x86 (32-bit)");
                strcpy(image_arch, v);
            } else if (strcmp(k, "ram") == 0) {
                scon->ram_size = atoi(v);
            } else if (strcmp(k, "display_resolution") == 0) {
                g_free(scon->display_resolution);
                scon->display_resolution = g_strdup(v);
            } else if (strcmp(k, "display_pixel_density") == 0) {
                scon->display_density = atoi(v);
            } else if (strcmp(k, "image_ver") == 0) {
                g_free(scon->platform_image_version);
                scon->platform_image_version = g_strdup(v);
            } else if (strcmp(k, "kernel_log") == 0) {
                char *expanded = expand_variables(v, vms_path, vm_name, image_arch);
                g_free(scon->kernel_log_file);
                scon->kernel_log_file = expanded;
                
                char *log_path = g_strdup(expanded);
                char *ext = strrchr(log_path, '.');
                if (ext) strcpy(ext, ".log");
                g_free(scon->emulator_log_file);
                scon->emulator_log_file = log_path;
            } else if (strcmp(k, "platform_version") == 0) {
                g_free(scon->platform_version);
                scon->platform_version = g_strdup(v);
            } else if (strcmp(k, "process_num") == 0) {
                scon->process_num = atoi(v);
            } else if (strcmp(k, "kernel") == 0) {
                char *expanded = expand_variables(v, vms_path, vm_name, image_arch);
                g_free(scon->kernel_path);
                scon->kernel_path = expanded;
            } else if (strcmp(k, "drive") == 0) {
                char* img_path = g_strdup_printf("%s/%s/emulimg-%s.%s", 
                         vms_path, vm_name, vm_name, image_arch);
                g_free(scon->platform_image_file);
                scon->platform_image_file = g_strdup(img_path);
            }
        }
        
        if (strstr(line, "-enable-kvm")) scon->cpu_virtualization = true;
        if (strstr(line, "-display sdl,gl=on") || strstr(line, "virtio-vga-gl")) {
            scon->gpu_virtualization = true;
        }
        if (strstr(line, "-netdev tap")) {
            g_free(scon->network_type);
            scon->network_type = g_strdup("Bridged");
        }
    }
    
    fclose(fp);
}

void tizen_free_vm_config(struct sdl2_console *scon)
{
    g_free(scon->vm_name);
    g_free(scon->skin_name);
    g_free(scon->cpu_arch);
    g_free(scon->display_resolution);
    g_free(scon->network_type);
    g_free(scon->platform_image_version);
    g_free(scon->platform_image_file);
    g_free(scon->kernel_log_file);
    g_free(scon->emulator_log_file);
    g_free(scon->platform_version);
    g_free(scon->kernel_path);
    
    scon->vm_name = scon->skin_name = scon->cpu_arch = NULL;
    scon->display_resolution = scon->network_type = NULL;
    scon->platform_image_version = scon->platform_image_file = NULL;
    scon->kernel_log_file = scon->emulator_log_file = NULL;
    scon->platform_version = scon->kernel_path = NULL;
}

/* =============================================================================
 * Window Management
 * ============================================================================= */

void tizen_show_detailed_info(struct sdl2_console *scon)
{
    if (scon->detailed_info_visible) return;
    
    const char *config_paths = launch_conf_file_path;
    
    bool config_loaded = false;
    if(config_paths) {
        tizen_parse_vm_config(scon, config_paths);
        config_loaded = true;
    }
    
    if (!config_loaded) {
        fprintf(stderr, "Could not find vm_launch.conf, using defaults\n");
        scon->vm_name = g_strdup("Unknown");
        scon->skin_name = g_strdup("Unknown");
        scon->cpu_arch = g_strdup("Unknown");
        scon->platform_version = g_strdup("Unknown");
        scon->platform_image_version = g_strdup("Unknown");
        scon->platform_image_file = g_strdup("Unknown");
        scon->kernel_log_file = g_strdup("Unknown");
        scon->emulator_log_file = g_strdup("Unknown");
        scon->kernel_path = g_strdup("Unknown");
        scon->display_resolution = g_strdup("Unknown");
        scon->network_type = g_strdup("NAT");
    }
    
    int main_x, main_y;
    SDL_GetWindowPosition(scon->real_window, &main_x, &main_y);
    
    if (!scon->detailed_info_initialized) {
        scon->detailed_info_window = SDL_CreateWindow(
            "Detailed Info",
            main_x + 100, main_y + 50,
            DETAILED_INFO_WIDTH, DETAILED_INFO_HEIGHT,
            SDL_WINDOW_SHOWN | SDL_WINDOW_ALWAYS_ON_TOP | SDL_WINDOW_RESIZABLE
        );
        
        if (scon->detailed_info_window) {
            scon->detailed_info_renderer = SDL_CreateRenderer(
                scon->detailed_info_window, -1, SDL_RENDERER_ACCELERATED
            );
            scon->detailed_info_initialized = true;
            scon->scroll_offset = 0;
        }
    } else {
        SDL_SetWindowPosition(scon->detailed_info_window, main_x + 100, main_y + 50);
        SDL_ShowWindow(scon->detailed_info_window);
    }
    
    scon->detailed_info_visible = true;
    tizen_draw_detailed_info(scon);
}

void tizen_hide_detailed_info(struct sdl2_console *scon)
{
    if (scon->detailed_info_visible) {
        scon->detailed_info_visible = false;
        if (scon->detailed_info_window) {
            SDL_HideWindow(scon->detailed_info_window);
        }
    }
}

void tizen_detailed_info_scroll(struct sdl2_console *scon, int direction)
{
    if (!scon->detailed_info_visible) return;
    
    scon->scroll_offset += DETAILED_INFO_ROW_HEIGHT * direction;
    
    if (scon->scroll_offset < 0) {
        scon->scroll_offset = 0;
    } else if (scon->scroll_offset > scon->max_scroll_offset) {
        scon->scroll_offset = scon->max_scroll_offset;
    }
    
    tizen_draw_detailed_info(scon);
}

/* =============================================================================
 * Drawing
 * ============================================================================= */

void tizen_draw_detailed_info(struct sdl2_console *scon)
{
    if (!scon->detailed_info_renderer || !scon->detailed_info_window) return;
    
    SDL_Renderer *renderer = scon->detailed_info_renderer;
    
    int window_width, window_height;
    SDL_GetWindowSize(scon->detailed_info_window, &window_width, &window_height);
    
    /* Use info color scheme */
    SDL_Color header_bg = {0, 120, 215, 255};
    SDL_Color header_text = {255, 255, 255, 255};
    SDL_Color table_header_bg = {230, 230, 230, 255};
    SDL_Color table_header_text = {80, 80, 80, 255};
    SDL_Color row_alt_bg = {245, 245, 245, 255};
    SDL_Color text_color = {33, 33, 33, 255};
    SDL_Color scrollbar_bg = {240, 240, 240, 255};
    SDL_Color scrollbar_thumb = {180, 180, 180, 255};
    SDL_Color column_sep = {200, 200, 200, 255};
    
    /* Clear background */
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderClear(renderer);
    
    int col1_width = 160;
    int col2_width = window_width - col1_width - 2 * DETAILED_INFO_PADDING - SCROLLBAR_WIDTH;
    
    /* Draw header */
    SDL_Rect header_rect = {0, 0, window_width, DETAILED_INFO_HEADER_HEIGHT};
    SDL_SetRenderDrawColor(renderer, header_bg.r, header_bg.g, header_bg.b, header_bg.a);
    SDL_RenderFillRect(renderer, &header_rect);
    
#ifdef CONFIG_SDL_TTF
    if (scon->menu_font) {
        SDL_Surface *surface = TTF_RenderText_Blended(scon->menu_font, "VM Information", header_text);
        if (surface) {
            SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
            if (texture) {
                SDL_Rect text_rect = {15, 10, surface->w, surface->h};
                SDL_RenderCopy(renderer, texture, NULL, &text_rect);
                SDL_DestroyTexture(texture);
            }
            SDL_FreeSurface(surface);
        }
    } else
#endif
    {
        ui_draw_bitmap_text(renderer, "VM Information", 15, 12, header_text);
    }
    
    /* Prepare info rows */
    InfoRow rows[16];
    int row_count = 0;
    
    rows[row_count].feature = "VM Name";
    snprintf(rows[row_count++].value, sizeof(rows[0].value), "%s", scon->vm_name ?: "N/A");
    
    rows[row_count].feature = "Skin Name";
    snprintf(rows[row_count++].value, sizeof(rows[0].value), "%s", scon->skin_name ?: "N/A");
    
    rows[row_count].feature = "CPU Architecture";
    snprintf(rows[row_count++].value, sizeof(rows[0].value), "%s", scon->cpu_arch ?: "N/A");
    
    rows[row_count].feature = "CPU Cores";
    snprintf(rows[row_count++].value, sizeof(rows[0].value), "%d", scon->process_num > 0 ? scon->process_num : 4);
    
    rows[row_count].feature = "RAM Size";
    snprintf(rows[row_count++].value, sizeof(rows[0].value), "%d MiB", scon->ram_size);
    
    rows[row_count].feature = "Display Resolution";
    snprintf(rows[row_count++].value, sizeof(rows[0].value), "%s", scon->display_resolution ?: "N/A");
    
    rows[row_count].feature = "Display Density";
    snprintf(rows[row_count++].value, sizeof(rows[0].value), "%d ppi", scon->display_density);
    
    rows[row_count].feature = "Network Connection";
    snprintf(rows[row_count++].value, sizeof(rows[0].value), "%s", scon->network_type ?: "NAT");
    
    rows[row_count].feature = "CPU Virtualization (KVM)";
    snprintf(rows[row_count++].value, sizeof(rows[0].value), "%s", 
             scon->cpu_virtualization ? "Enabled" : "Disabled");
    
    rows[row_count].feature = "GPU Virtualization";
    snprintf(rows[row_count++].value, sizeof(rows[0].value), "%s", 
             scon->gpu_virtualization ? "Enabled" : "Disabled");
    
    rows[row_count].feature = "Platform Version";
    snprintf(rows[row_count++].value, sizeof(rows[0].value), "%s", scon->platform_version ?: "N/A");
    
    rows[row_count].feature = "Platform Image Version";
    snprintf(rows[row_count++].value, sizeof(rows[0].value), "%s", scon->platform_image_version ?: "N/A");
    
    rows[row_count].feature = "Platform Image File";
    snprintf(rows[row_count++].value, sizeof(rows[0].value), "%s", scon->platform_image_file ?: "N/A");
    
    rows[row_count].feature = "Kernel Path";
    snprintf(rows[row_count++].value, sizeof(rows[0].value), "%s", scon->kernel_path ?: "N/A");
    
    rows[row_count].feature = "Kernel Log File";
    snprintf(rows[row_count++].value, sizeof(rows[0].value), "%s", scon->kernel_log_file ?: "N/A");
    
    rows[row_count].feature = "Emulator Log File";
    snprintf(rows[row_count++].value, sizeof(rows[0].value), "%s", scon->emulator_log_file ?: "N/A");
    
    /* Calculate scroll bounds */
    int total_content_height = row_count * DETAILED_INFO_ROW_HEIGHT + DETAILED_INFO_TABLE_HEADER;
    int visible_height = window_height - DETAILED_INFO_HEADER_HEIGHT - DETAILED_INFO_PADDING;
    scon->max_scroll_offset = total_content_height - visible_height;
    if (scon->max_scroll_offset < 0) scon->max_scroll_offset = 0;
    
    /* Clip rect for scrollable area */
    SDL_Rect clip_rect = {0, DETAILED_INFO_HEADER_HEIGHT, window_width, visible_height};
    SDL_RenderSetClipRect(renderer, &clip_rect);
    
    /* Draw table header */
    int y = DETAILED_INFO_HEADER_HEIGHT;
    
    SDL_Rect col1_header = {DETAILED_INFO_PADDING, y, col1_width, DETAILED_INFO_TABLE_HEADER};
    SDL_Rect col2_header = {DETAILED_INFO_PADDING + col1_width, y, col2_width, DETAILED_INFO_TABLE_HEADER};
    
    SDL_SetRenderDrawColor(renderer, table_header_bg.r, table_header_bg.g, table_header_bg.b, table_header_bg.a);
    SDL_RenderFillRect(renderer, &col1_header);
    SDL_RenderFillRect(renderer, &col2_header);
    
#ifdef CONFIG_SDL_TTF
    if (scon->menu_font) {
        SDL_Surface *surface1 = TTF_RenderText_Blended(scon->menu_font, "Property", table_header_text);
        SDL_Surface *surface2 = TTF_RenderText_Blended(scon->menu_font, "Value", table_header_text);
        if (surface1) {
            SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface1);
            if (texture) {
                SDL_Rect text_rect = {DETAILED_INFO_PADDING + 5, y + 7, surface1->w, surface1->h};
                SDL_RenderCopy(renderer, texture, NULL, &text_rect);
                SDL_DestroyTexture(texture);
            }
            SDL_FreeSurface(surface1);
        }
        if (surface2) {
            SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface2);
            if (texture) {
                SDL_Rect text_rect = {DETAILED_INFO_PADDING + col1_width + 5, y + 7, surface2->w, surface2->h};
                SDL_RenderCopy(renderer, texture, NULL, &text_rect);
                SDL_DestroyTexture(texture);
            }
            SDL_FreeSurface(surface2);
        }
    } else
#endif
    {
        ui_draw_bitmap_text(renderer, "Property", DETAILED_INFO_PADDING + 5, y + 10, text_color);
        ui_draw_bitmap_text(renderer, "Value", DETAILED_INFO_PADDING + col1_width + 5, y + 10, text_color);
    }
    
    y += DETAILED_INFO_TABLE_HEADER;
    
    /* Draw data rows */
    for (int i = 0; i < row_count; i++) {
        int row_y = y + i * DETAILED_INFO_ROW_HEIGHT - scon->scroll_offset;
        
        if (row_y + DETAILED_INFO_ROW_HEIGHT < DETAILED_INFO_HEADER_HEIGHT || row_y > window_height) continue;
        
        /* Alternating background */
        if (i % 2 == 1) {
            SDL_Rect row_rect = {DETAILED_INFO_PADDING, row_y, col1_width + col2_width, DETAILED_INFO_ROW_HEIGHT};
            SDL_SetRenderDrawColor(renderer, row_alt_bg.r, row_alt_bg.g, row_alt_bg.b, row_alt_bg.a);
            SDL_RenderFillRect(renderer, &row_rect);
        }
        
#ifdef CONFIG_SDL_TTF
        if (scon->menu_font) {
            SDL_Surface *surface = TTF_RenderText_Blended(scon->menu_font, rows[i].feature, text_color);
            if (surface) {
                SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
                if (texture) {
                    SDL_Rect text_rect = {DETAILED_INFO_PADDING + 5, row_y + 5, surface->w, surface->h};
                    SDL_RenderCopy(renderer, texture, NULL, &text_rect);
                    SDL_DestroyTexture(texture);
                }
                SDL_FreeSurface(surface);
            }
            
            surface = TTF_RenderText_Blended(scon->menu_font, rows[i].value, text_color);
            if (surface) {
                SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
                if (texture) {
                    SDL_Rect text_rect = {DETAILED_INFO_PADDING + col1_width + 5, row_y + 5, surface->w, surface->h};
                    SDL_RenderCopy(renderer, texture, NULL, &text_rect);
                    SDL_DestroyTexture(texture);
                }
                SDL_FreeSurface(surface);
            }
        } else
#endif
        {
            ui_draw_bitmap_text(renderer, rows[i].feature, DETAILED_INFO_PADDING + 5, row_y + 8, text_color);
            ui_draw_bitmap_text(renderer, rows[i].value, DETAILED_INFO_PADDING + col1_width + 5, row_y + 8, text_color);
        }
    }
    
    SDL_RenderSetClipRect(renderer, NULL);
    
    /* Draw scrollbar */
    if (scon->max_scroll_offset > 0) {
        int scrollbar_x = window_width - SCROLLBAR_WIDTH - 2;
        int scrollbar_height = visible_height;
        
        SDL_Rect sb_bg = {scrollbar_x, DETAILED_INFO_HEADER_HEIGHT, SCROLLBAR_WIDTH, scrollbar_height};
        SDL_SetRenderDrawColor(renderer, scrollbar_bg.r, scrollbar_bg.g, scrollbar_bg.b, scrollbar_bg.a);
        SDL_RenderFillRect(renderer, &sb_bg);
        
        int thumb_height = (visible_height * visible_height) / total_content_height;
        if (thumb_height < 20) thumb_height = 20;
        int thumb_y = DETAILED_INFO_HEADER_HEIGHT + (scon->scroll_offset * (scrollbar_height - thumb_height)) / scon->max_scroll_offset;
        
        SDL_Rect thumb = {scrollbar_x, thumb_y, SCROLLBAR_WIDTH, thumb_height};
        SDL_SetRenderDrawColor(renderer, scrollbar_thumb.r, scrollbar_thumb.g, scrollbar_thumb.b, scrollbar_thumb.a);
        SDL_RenderFillRect(renderer, &thumb);
    }
    
    /* Draw column separator */
    SDL_SetRenderDrawColor(renderer, column_sep.r, column_sep.g, column_sep.b, column_sep.a);
    SDL_RenderDrawLine(renderer, DETAILED_INFO_PADDING + col1_width, DETAILED_INFO_HEADER_HEIGHT, 
                        DETAILED_INFO_PADDING + col1_width, window_height);
    
    SDL_RenderPresent(renderer);
}