/*
 * Emulator Control Server - SD Card Handler
 *
 * Copyright (C) 2015 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * MunKyu Im       <munkyu.im@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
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
#include "util/maru_device_hotplug.h"
#include "debug_ch.h"
#include "emul_state.h"

MULTI_DEBUG_CHANNEL(qemu, ecs);

static char *get_old_tizen_sdk_data_path(void)
{
    char *tizen_sdk_data_path = NULL;

    LOG_INFO("try to search tizen-sdk-data path in another way.\n");

#ifndef CONFIG_WIN32
    char tizen_sdk_data[] = "/tizen-sdk-data";
    int tizen_sdk_data_len = 0;
    char *home_dir;

    home_dir = (char *)g_getenv("HOME");
    if (!home_dir) {
        home_dir = (char *)g_get_home_dir();
    }

    tizen_sdk_data_len = strlen(home_dir) + sizeof(tizen_sdk_data) + 1;
    tizen_sdk_data_path = g_malloc(tizen_sdk_data_len);
    if (!tizen_sdk_data_path) {
        LOG_SEVERE("failed to allocate memory.\n");
        return NULL;
    }
    g_strlcpy(tizen_sdk_data_path, home_dir, tizen_sdk_data_len);
    g_strlcat(tizen_sdk_data_path, tizen_sdk_data, tizen_sdk_data_len);

#else
    char tizen_sdk_data[] = "\\tizen-sdk-data\\";
    gint tizen_sdk_data_len = 0;
    HKEY hKey;
    char strLocalAppDataPath[1024] = { 0 };
    DWORD dwBufLen = 1024;

    RegOpenKeyEx(HKEY_CURRENT_USER,
            "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Shell Folders",
            0, KEY_QUERY_VALUE, &hKey);

    RegQueryValueEx(hKey, "Local AppData", NULL,
            NULL, (LPBYTE)strLocalAppDataPath, &dwBufLen);
    RegCloseKey(hKey);

    tizen_sdk_data_len = strlen(strLocalAppDataPath) + sizeof(tizen_sdk_data) + 1;
    tizen_sdk_data_path = g_malloc(tizen_sdk_data_len);
    if (!tizen_sdk_data_path) {
        LOG_SEVERE("failed to allocate memory.\n");
        return NULL;
    }

    g_strlcpy(tizen_sdk_data_path, strLocalAppDataPath, tizen_sdk_data_len);
    g_strlcat(tizen_sdk_data_path, tizen_sdk_data, tizen_sdk_data_len);
#endif

    LOG_INFO("tizen-sdk-data path: %s\n", tizen_sdk_data_path);
    return tizen_sdk_data_path;
}

/*
 *  get tizen-sdk-data path from sdk.info.
 */
char *get_tizen_sdk_data_path(void)
{
    char const *emul_bin_path = NULL;
    char *sdk_info_file_path = NULL;
    char *tizen_sdk_data_path = NULL;
#ifndef CONFIG_WIN32
    const char *sdk_info = "../../../../../sdk.info";
#else
    const char *sdk_info = "..\\..\\..\\..\\..\\sdk.info";
#endif
    const char sdk_data_var[] = "TIZEN_SDK_DATA_PATH";

    FILE *sdk_info_fp = NULL;
    int sdk_info_path_len = 0;

    LOG_TRACE("%s\n", __func__);

    emul_bin_path = get_bin_path();
    if (!emul_bin_path) {
        LOG_SEVERE("failed to get emulator path.\n");
        return NULL;
    }

    sdk_info_path_len = strlen(emul_bin_path) + strlen(sdk_info) + 1;
    sdk_info_file_path = g_malloc(sdk_info_path_len);
    if (!sdk_info_file_path) {
        LOG_SEVERE("failed to allocate sdk-data buffer.\n");
        return NULL;
    }

    g_snprintf(sdk_info_file_path, sdk_info_path_len, "%s%s",
            emul_bin_path, sdk_info);
    LOG_INFO("sdk.info path: %s\n", sdk_info_file_path);

    sdk_info_fp = fopen(sdk_info_file_path, "r");
    g_free(sdk_info_file_path);

    if (sdk_info_fp) {
        LOG_TRACE("Succeeded to open [sdk.info].\n");

        char tmp[256] = { '\0', };
        char *tmpline = NULL;
        while (fgets(tmp, sizeof(tmp), sdk_info_fp) != NULL) {
            if ((tmpline = g_strstr_len(tmp, sizeof(tmp), sdk_data_var))) {
                tmpline += strlen(sdk_data_var) + 1; // 1 for '='
                break;
            }
        }

        if (tmpline) {
            if (tmpline[strlen(tmpline) - 1] == '\n') {
                tmpline[strlen(tmpline) - 1] = '\0';
            }
            if (tmpline[strlen(tmpline) - 1] == '\r') {
                tmpline[strlen(tmpline) - 1] = '\0';
            }

            tizen_sdk_data_path = g_malloc(strlen(tmpline) + 1);
            g_strlcpy(tizen_sdk_data_path, tmpline, strlen(tmpline) + 1);

            LOG_INFO("tizen-sdk-data path: %s\n", tizen_sdk_data_path);

            fclose(sdk_info_fp);
            return tizen_sdk_data_path;
        }

        fclose(sdk_info_fp);
    }

    // legacy mode
    LOG_SEVERE("Failed to open [sdk.info].\n");

    return get_old_tizen_sdk_data_path();
}

static char* get_emulator_sdcard_path(void)
{
    char *emulator_sdcard_path = NULL;
    char *tizen_sdk_data = NULL;

#ifndef CONFIG_WIN32
    char emulator_sdcard[] = "/emulator/sdcard/";
#else
    char emulator_sdcard[] = "\\emulator\\sdcard\\";
#endif

    LOG_TRACE("emulator_sdcard: %s, %zu\n", emulator_sdcard, sizeof(emulator_sdcard));

    tizen_sdk_data = get_tizen_sdk_data_path();
    if (!tizen_sdk_data) {
        LOG_SEVERE("failed to get tizen-sdk-data path.\n");
        return NULL;
    }

    emulator_sdcard_path =
        g_malloc(strlen(tizen_sdk_data) + sizeof(emulator_sdcard) + 1);
    if (!emulator_sdcard_path) {
        LOG_SEVERE("failed to allocate memory.\n");
        return NULL;
    }

    g_snprintf(emulator_sdcard_path, strlen(tizen_sdk_data) + sizeof(emulator_sdcard),
             "%s%s", tizen_sdk_data, emulator_sdcard);

    g_free(tizen_sdk_data);
    LOG_TRACE("sdcard path: %s\n", emulator_sdcard_path);
    return emulator_sdcard_path;
}

static char* get_sdcard_img_path(char* sdcard_img_name, size_t dataLen) {
    char* sdcard_img_path = NULL;
    char* sdcard_path = NULL;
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

    sdcard_path = get_emulator_sdcard_path();
    if (sdcard_path != NULL) {
        sdcard_img_path = g_malloc(MAXBUFLEN);
        g_strlcpy(sdcard_img_path, sdcard_path, MAXBUFLEN);
        g_strlcat(sdcard_img_path, sdcard_img_name, MAXBUFLEN);
        LOG_TRACE("sdcard img path: [%s] length: %d\n", sdcard_img_path, strlen(sdcard_img_path));
        g_free(sdcard_path);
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
        length += sprintf(data + length,
                "\nimage: %s\n"
                "file format: %s\n"
                "virtual size: %s (%" PRId64 " bytes)\n"
                "disk size: %s\n",
                image_info->filename, image_info->format, size_buf,
                image_info->virtual_size,
                dsize_buf);

        if (image_info->has_encrypted && image_info->encrypted) {
            length += sprintf(data + length, "encrypted: yes\n");
        }

        if (image_info->has_cluster_size) {
            length += sprintf(data + length, "cluster_size: %" PRId64 "", image_info->cluster_size);
        }
    }

    qapi_free_BlockInfoList(block_list);
    LOG_INFO("sdcard data: %s\n", data);
    if (data[0] == 0) {
        make_send_device_ntf((char*)MSG_TYPE_SDCARD, GROUP_SDCARD, ACT_SDCARD_DETACH_STATUS, NULL);
    } else {
        make_send_device_ntf((char*)MSG_TYPE_SDCARD, GROUP_SDCARD, ACT_SDCARD_ATTACH_STATUS, data);
    }
}

void handle_sdcard(char* dataBuf, size_t dataLen)
{
    int err_no = 0;
    char ret = 0;
    if (dataBuf != NULL && strlen(dataBuf) > 0) {
        ret = dataBuf[0];

        if (ret == '0' ) {
            /* detach sdcard */
            char* sdcard_img_path = get_sdcard_img_path(dataBuf + 2, dataLen);
            LOG_TRACE("sdcard_img_path: %s\n", sdcard_img_path);
            err_no = remove_sdcard_lock_os(sdcard_img_path);
            if (err_no == 0 && is_sdcard_attached()) {
                do_hotplug(DETACH_SDCARD, sdcard_img_path, strlen(sdcard_img_path) + 1);
                make_send_device_ntf((char*)MSG_TYPE_SDCARD, GROUP_SDCARD,
                        ACT_SDCARD_DETACH, g_path_get_basename(sdcard_img_path));
            } else {
                LOG_SEVERE("failed to umount: %s, err_no: %d\n", sdcard_img_path, err_no);
                make_send_device_ntf((char*)MSG_TYPE_SDCARD, GROUP_SDCARD,
                        err_no, g_path_get_basename(sdcard_img_path));
            }
            g_free(sdcard_img_path);
        } else if (ret == '1') {
            /* attach sdcard */
            char* sdcard_img_path = get_sdcard_img_path(dataBuf + 2, dataLen);
            LOG_TRACE("sdcard_img_path: %s\n", sdcard_img_path);
            if (!is_sdcard_attached() && make_sdcard_lock_os(sdcard_img_path)) {
                do_hotplug(ATTACH_SDCARD, sdcard_img_path, strlen(sdcard_img_path) + 1);
                make_send_device_ntf((char*)MSG_TYPE_SDCARD, GROUP_SDCARD,
                        ACT_SDCARD_ATTACH, g_path_get_basename(sdcard_img_path));
            } else {
                make_send_device_ntf((char*)MSG_TYPE_SDCARD, GROUP_SDCARD,
                        ACT_SDCARD_ATTACH_FAIL, g_path_get_basename(sdcard_img_path));
            }
            g_free(sdcard_img_path);

        } else if (ret == '2') {
            send_sdcard_status();
        } else {
            LOG_SEVERE("!!! unknown command : %c\n", ret);
        }
    } else {
        LOG_SEVERE("!!! unknown data : %c\n", ret);
    }
}


