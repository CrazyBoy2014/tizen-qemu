/*
 * Emulator Control Server - SD Card Handler
 *
 * Copyright (C) 2015 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Chulho Song     <ch81.song@samsung.com>
 * MunKyu Im       <munkyu.im@samsung.com>
 * SeokYeon Hwang  <syeon.hwang@samsung.com>
 * Sangho Park     <sangho.p@samsung.com>
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA 02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

#include "ecs_sdcard.h"
#include "ecs.h"
#include "util/osutil.h"
#include "util/device_hotplug.h"
#include "qapi/qapi-commands-block.h"
#include "debug_ch.h"
#include "emul_state.h"

#include "block/aio.h"       // Add for AIO context functions
#include "qemu/main-loop.h"  // Add for main loop functions

MULTI_DEBUG_CHANNEL(qemu, ecs);

static AioContext *main_aio_context;
static QEMUBH *sdcard_status_bh;

static char bh_action;
static char *bh_data_buf = NULL;
static size_t bh_data_len = 0;

static char *get_sdcard_full_path(char *sdcard_img_name, size_t dataLen)
{
    char *sdcard_img_path = NULL;
    const char *sdcard_path = NULL;
    if (sdcard_img_name == NULL || dataLen < 3) {
        return NULL;
    }
    dataLen = dataLen - 3;
    if (sdcard_img_name[dataLen] == '\n') {
        sdcard_img_name[dataLen] = '\0';
        LOG_TRACE("sdcard_img_name: %s\n", sdcard_img_name);
    } else {
        LOG_SEVERE("wrong sdcard message!\n");
        return NULL;
    }

    sdcard_path = get_sdcard_image_path();
    if (sdcard_path != NULL) {
        sdcard_img_path = g_malloc(MAXBUFLEN);
        g_strlcpy(sdcard_img_path, sdcard_path, MAXBUFLEN);
        g_strlcat(sdcard_img_path, sdcard_img_name, MAXBUFLEN);
        LOG_TRACE("sdcard img path: [%s] length: %zu\n", sdcard_img_path, strlen(sdcard_img_path));
        g_free((void *)sdcard_path);
        return sdcard_img_path;
    }
    return NULL;
}

static char *get_human_readable_size(char *buf, int buf_size, int64_t size)
{
    static const char suffixes[NB_SUFFIXES] = "KMGT";
    int64_t base;
    int i;

    if (size <= 999) {
        snprintf(buf, buf_size, "%" PRId64, size);
    } else {
        base = 1024;
        for (i = 0; i < NB_SUFFIXES; i++) {
            if (size < (10 * base)) {
                snprintf(buf, buf_size, "%0.1f%c",
                         (double)size / base,
                         suffixes[i]);
                break;
            } else if (size < (1000 * base) || i == (NB_SUFFIXES - 1)) {
                snprintf(buf, buf_size, "%" PRId64 "%c",
                         ((size + (base >> 1)) / base),
                         suffixes[i]);
                break;
            }
            base = base * 1024;
        }
    }
    return buf;
}

static void send_sdcard_status(void)
{
    BlockInfoList *block_list, *info;
    ImageInfo *image_info;
    char data[READ_BUF_LEN];
    memset(data, 0, READ_BUF_LEN);
    int length = 0;
    char size_buf[128], dsize_buf[128];
    memset(dsize_buf, 0, 128);
    block_list = qmp_query_block(NULL);
    for (info = block_list; info; info = info->next) {
        if (g_str_has_prefix(info->value->device, SDCARD_ID_PREFIX) == false) {
            continue;
        }
        if (info->value->removable) {
            continue;
        }
        image_info = info->value->inserted->image;
        if (!image_info->has_actual_size) {
            snprintf(dsize_buf, sizeof(dsize_buf), "unavailable");
        } else {
            get_human_readable_size(dsize_buf, sizeof(dsize_buf),
                    image_info->actual_size);
        }
        get_human_readable_size(size_buf, sizeof(size_buf), image_info->virtual_size);
        length += snprintf(data + length, (sizeof(data) - length),
                "\nimage: %s\n"
                "file format: %s\n"
                "virtual size: %s (%" PRId64 " bytes)\n"
                "disk size: %s\n",
                image_info->filename, image_info->format, size_buf,
                image_info->virtual_size,
                dsize_buf);

        if (image_info->has_encrypted && image_info->encrypted) {
            length += snprintf(data + length, (sizeof(data) - length), "encrypted: yes\n");
        }

        if (image_info->has_cluster_size) {
            length += snprintf(data + length, (sizeof(data) - length), "cluster_size: %" PRId64 "", image_info->cluster_size);
        }
    }

    qapi_free_BlockInfoList(block_list);
    LOG_INFO("sdcard data: %s\n", data);
    if (is_sdcard_attached() && data[0] != 0) {
        make_send_device_ntf((char *)MSG_TYPE_SDCARD, GROUP_SDCARD, ACT_SDCARD_ATTACH_STATUS, data);
    } else {
        make_send_device_ntf((char *)MSG_TYPE_SDCARD, GROUP_SDCARD, ACT_SDCARD_DETACH_STATUS, NULL);
    }
}

// void handle_sdcard(char *dataBuf, size_t dataLen)
// {
//     int err_no = 0;
//     char ret = 0;
//     if (dataBuf != NULL && strlen(dataBuf) > 0) {
//         ret = dataBuf[0];

//         if (ret == '0') {
//             /* detach sdcard */
//             char *sdcard_full_path = get_sdcard_full_path(dataBuf + 2, dataLen);
//             LOG_TRACE("sdcard_full_path: %s\n", sdcard_full_path);
//             err_no = remove_sdcard_lock_os(sdcard_full_path);
//             if (err_no == 0 && is_sdcard_attached()) {
//                 do_hotplug(DETACH_SDCARD, sdcard_full_path, strlen(sdcard_full_path) + 1);
//             } else {
//                 LOG_SEVERE("failed to umount: %s, err_no: %d\n", sdcard_full_path, err_no);
//                 make_send_device_ntf((char *)MSG_TYPE_SDCARD, GROUP_SDCARD,
//                         err_no, g_path_get_basename(sdcard_full_path));
//             }
//             g_free(sdcard_full_path);
//         } else if (ret == '1') {
//             /* attach sdcard */
//             char *sdcard_full_path = get_sdcard_full_path(dataBuf + 2, dataLen);
//             LOG_TRACE("sdcard_full_path: %s\n", sdcard_full_path);
//             if (!is_sdcard_attached() && make_sdcard_lock_os(sdcard_full_path)) {
//                 do_hotplug(ATTACH_SDCARD, sdcard_full_path, strlen(sdcard_full_path) + 1);
//             } else {
//                 make_send_device_ntf((char *)MSG_TYPE_SDCARD, GROUP_SDCARD,
//                         ACT_SDCARD_ATTACH_FAIL, g_path_get_basename(sdcard_full_path));
//             }
//             g_free(sdcard_full_path);

//         } else if (ret == '2') {
//             send_sdcard_status();
//         } else {
//             LOG_SEVERE("!!! unknown command : %c\n", ret);
//         }
//     } else {
//         LOG_SEVERE("!!! unknown data : %c\n", ret);
//     }
// }


// Create the bottom half callback function
static void sdcard_bh_callback(void *opaque) {
    // This function runs in the main thread context via AIO
    char ret = bh_action;
    
    switch (ret) {
        case '0': // detach
            // Process detach logic here (safe in main thread)
            {
                char *sdcard_full_path = get_sdcard_full_path(bh_data_buf + 2, bh_data_len);
                LOG_TRACE("sdcard_full_path: %s\n", sdcard_full_path);
                int err_no = remove_sdcard_lock_os(sdcard_full_path);
                if (err_no == 0 && is_sdcard_attached()) {
                    do_hotplug(DETACH_SDCARD, sdcard_full_path, strlen(sdcard_full_path) + 1);
                } else {
                    LOG_SEVERE("failed to umount: %s, err_no: %d\n", sdcard_full_path, err_no);
                    make_send_device_ntf((char *)MSG_TYPE_SDCARD, GROUP_SDCARD,
                            err_no, g_path_get_basename(sdcard_full_path));
                }
                g_free(sdcard_full_path);
            }
            break;
        case '1': // attach
            // Process attach logic here (safe in main thread)
            {
                char *sdcard_full_path = get_sdcard_full_path(bh_data_buf + 2, bh_data_len);
                LOG_TRACE("sdcard_full_path: %s\n", sdcard_full_path);
                if (!is_sdcard_attached() && make_sdcard_lock_os(sdcard_full_path)) {
                    do_hotplug(ATTACH_SDCARD, sdcard_full_path, strlen(sdcard_full_path) + 1);
                } else {
                    make_send_device_ntf((char *)MSG_TYPE_SDCARD, GROUP_SDCARD,
                            ACT_SDCARD_ATTACH_FAIL, g_path_get_basename(sdcard_full_path));
                }
                g_free(sdcard_full_path);
            }
            break;
        case '2': // status
            // Move the original send_sdcard_status logic here
            send_sdcard_status();
            break;
    }
    
    // Clean up
    if (bh_data_buf) {
        g_free(bh_data_buf);
        bh_data_buf = NULL;
    }
}

// Initialize with AIO context (call this during module initialization)
void ecs_sdcard_init_with_aio(void) {
    // Get the main AIO context (this is the key difference from regular BH)
    main_aio_context = qemu_get_aio_context();
    
    // Create bottom half bound to the main AIO context
    sdcard_status_bh = aio_bh_new(main_aio_context, sdcard_bh_callback, NULL);
}

// Modified handle_sdcard function
void handle_sdcard(char *dataBuf, size_t dataLen) {
    LOG_TRACE("databuf = %s\n", dataBuf);
    if (dataBuf != NULL && strlen(dataBuf) > 0) {
        char ret = dataBuf[0];
        // Store data for bottom half (in global variables)
        bh_action = ret;
        if (bh_data_buf) {
            g_free(bh_data_buf);
        }
        bh_data_buf = g_memdup(dataBuf, dataLen);
        bh_data_len = dataLen;
        
        // Schedule the bottom half to run in main thread via AIO context
        qemu_bh_schedule(sdcard_status_bh);
    }
}