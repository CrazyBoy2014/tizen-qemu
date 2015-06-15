/* Emulator Control Server
 *
 * Copyright (c) 2013 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  Jinhyung choi   <jinhyung2.choi@samsung.com>
 *  MunKyu Im       <munkyu.im@samsung.com>
 *  Daiyoung Kim    <daiyoung777.kim@samsung.com>
 *  YeongKyoon Lee  <yeongkyoon.lee@samsung.com>
 *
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
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

#include <string.h>
#include <stdlib.h>

#include "qemu-common.h"
#include "fsdev/qemu-fsdev.h"

#include "hw/virtio/maru_virtio_vmodem.h"
#include "hw/virtio/maru_virtio_evdi.h"
#include "hw/virtio/maru_virtio_jack.h"
#include "hw/virtio/maru_virtio_power.h"

#include "util/maru_device_hotplug.h"
#include "util/hds.h"
#include "emul_state.h"
#include "ecs.h"
#include "debug_ch.h"
#include "util/osutil.h"

#include "skin/maruskin_client.h"

MULTI_DEBUG_CHANNEL(qemu, ecs);

#define MAX_PKGS_LIST       1024
#define MAX_SDB_TRIAL       10
#define SLEEP_WAIT_SDB      500 // ms
#define SLEEP_CONNECT_SDB   1000 // ms

static QemuThread sdb_thread_id;
static QemuThread hds_thread_id;

extern QemuMutex mutex_location_data;
static char location_data[MAX_INJECTOR_REQ_DATA];
static void send_gen_injector_ntf(const char* cmd, int cmdlen, int grp, int act, char* on)
{
    int msglen = 0, datalen = 0;
    type_length length  = 0;
    type_group group = grp;
    type_action action = act;

    if (cmd == NULL || cmdlen > 10)
        return;

    if (on == NULL) {
        msglen = 14;
    } else {
        datalen = strlen(on);
        length  = (unsigned short)datalen;

        msglen = datalen + 15;
    }

    char* status_msg = (char*) malloc(msglen);
    if(!status_msg)
        return;

    memset(status_msg, 0, msglen);

    memcpy(status_msg, cmd, cmdlen);
    memcpy(status_msg + 10, &length, sizeof(unsigned short));
    memcpy(status_msg + 12, &group, sizeof(unsigned char));
    memcpy(status_msg + 13, &action, sizeof(unsigned char));

    if (on != NULL) {
        memcpy(status_msg + 14, on, datalen);
    }

    send_injector_ntf(status_msg, msglen);

    free(status_msg);
}

static void msgproc_injector_ans(ECS_Client* ccli, const char* category, bool succeed)
{
    if (ccli == NULL) {
        return;
    }
    int catlen = 0;
    ECS__Master master = ECS__MASTER__INIT;
    ECS__InjectorAns ans = ECS__INJECTOR_ANS__INIT;

    LOG_TRACE("injector ans - category : %s, succed : %d\n", category, succeed);

    catlen = strlen(category);
    ans.category = (char*) g_malloc0(catlen + 1);
    memcpy(ans.category, category, catlen);

    ans.errcode = !succeed;
    master.type = ECS__MASTER__TYPE__INJECTOR_ANS;
    master.injector_ans = &ans;

    pb_to_all_clients(&master);

    if (ans.category)
        g_free(ans.category);
}

static bool injector_send(ECS_Client* ccli, ECS__InjectorReq* msg, char* cmd)
{
    int sndlen = 15; // HEADER(CMD + LENGTH + GROUP + ACTION) + 1
    const char* msg_data;
    char* sndbuf;
    bool ret = false;
    type_group group;

    group = (type_group) (msg->group & 0xff);

    if (msg->has_data && msg->data.data && msg->data.len > 0)
        sndlen += msg->data.len;

    sndbuf = (char*) g_malloc0(sndlen);
    if (!sndbuf) {
        msgproc_injector_ans(ccli, cmd, false);
        return false;
    }

    memcpy(sndbuf, cmd, 10);
    memcpy(sndbuf + 10, &msg->length, 2);
    memcpy(sndbuf + 12, &msg->group, 1);
    memcpy(sndbuf + 13, &msg->action, 1);

    if (msg->has_data && msg->data.data && msg->data.len > 0) {
        msg_data = (const char*)msg->data.data;
        memcpy(sndbuf + 14, msg_data, msg->data.len);
        LOG_TRACE(">> print len = %zd, data\" %s\"\n", msg->data.len, msg_data);
    }

    if(strcmp(cmd, "telephony") == 0) {
        LOG_TRACE("telephony msg >>");
        ret = send_to_vmodem(route_ij, sndbuf, sndlen);
    } else {
        LOG_TRACE("evdi msg >> %s", cmd);
        ret = send_to_evdi(route_ij, sndbuf, sndlen);
    }

    g_free(sndbuf);

    if (group != MSG_GROUP_STATUS) {
        msgproc_injector_ans(ccli, cmd, ret);
    }

    if (!ret) {
        return false;
    }

    return true;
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
        sdcard_img_path = g_malloc(DEFAULTBUFLEN);
        g_strlcpy(sdcard_img_path, sdcard_path, DEFAULTBUFLEN);
        g_strlcat(sdcard_img_path, sdcard_img_name, DEFAULTBUFLEN);
        LOG_TRACE("sdcard img path: [%s] length: %d\n", sdcard_img_path, strlen(sdcard_img_path));
        g_free(sdcard_path);
        return sdcard_img_path;
    }
    return NULL;
}

static int handle_sdcard(char* dataBuf, size_t dataLen)
{
    int err_no = 0;
    char ret = 0;
    if (dataBuf != NULL){
        ret = dataBuf[0];

        if (ret == '0' ) {
            /* umount sdcard */
            LOG_INFO("datalen: %d\n", dataLen);
            char* sdcard_img_path = get_sdcard_img_path(dataBuf + 2, dataLen);
            err_no = remove_sdcard_lock_os(sdcard_img_path);
            if (errno == 0 && is_sdcard_attached()) {
                do_hotplug(DETACH_SDCARD, NULL, 0);
            } else {
                LOG_SEVERE("failed to umount: %s\n", sdcard_img_path);
                send_gen_injector_ntf(MSG_TYPE_SDCARD, 6, 11, err_no, NULL);
                return err_no;
            }
            g_free(sdcard_img_path);
        } else if (ret == '1') {
            /* mount sdcard */
            LOG_INFO("datalen: %d\n", dataLen);
            char* sdcard_img_path = get_sdcard_img_path(dataBuf + 2, dataLen);
            if ( !is_sdcard_attached() && make_sdcard_lock_os(sdcard_img_path)) {
                do_hotplug(ATTACH_SDCARD, sdcard_img_path, strlen(sdcard_img_path) + 1);
                send_gen_injector_ntf(MSG_TYPE_SDCARD, 6, 11, 0, NULL);
            } else {
                send_gen_injector_ntf(MSG_TYPE_SDCARD, 6, 11, 5, NULL);
                return ERR_LCK;
            }
            g_free(sdcard_img_path);

        } else if (ret == '2') {
            LOG_TRACE("sdcard status 2 bypass\n" );
        } else {
            LOG_SEVERE("!!! unknown command : %c\n", ret);
            return ret;
        }
    } else {
        LOG_SEVERE("!!! unknown data : %c\n", ret);
        return ret;
    }
    return ERR_SUCCESS;
}

static bool injector_req_sdcard(ECS_Client* ccli, ECS__InjectorReq* msg, char *cmd)
{
    if (msg->has_data) {
        LOG_TRACE("msg(%zu) : %s\n", msg->data.len, msg->data.data);
        if (handle_sdcard((char*) msg->data.data, msg->data.len) > 0) {
            return false;
        }
    } else {
        LOG_SEVERE("has no msg\n");
    }

    injector_send(ccli, msg, cmd);

    return true;
}

static void send_status_injector_ntf(const char* cmd, int cmdlen, int act, char* on)
{
    int msglen = 0, datalen = 0;
    type_length length  = 0;
    type_group group = MSG_GROUP_STATUS;
    type_action action = act;

    if (cmd == NULL || cmdlen > 10)
        return;

    if (on == NULL) {
        msglen = 14;
    } else {
        datalen = strlen(on);
        length  = (unsigned short)datalen;

        msglen = datalen + 15;
    }

    char* status_msg = (char*) malloc(msglen);
    if(!status_msg)
        return;

    memset(status_msg, 0, msglen);

    memcpy(status_msg, cmd, cmdlen);
    memcpy(status_msg + 10, &length, sizeof(unsigned short));
    memcpy(status_msg + 12, &group, sizeof(unsigned char));
    memcpy(status_msg + 13, &action, sizeof(unsigned char));

    if (on != NULL) {
        memcpy(status_msg + 14, on, datalen);
    }

    send_injector_ntf(status_msg, msglen);

    free(status_msg);
}

static bool injector_req_sensor(ECS_Client* ccli, ECS__InjectorReq* msg, char *cmd)
{
    char data[MAX_INJECTOR_REQ_DATA];
    type_group group;
    type_action action;

    memset(data, 0, MAX_INJECTOR_REQ_DATA);
    group = (type_group) (msg->group & 0xff);
    action = (type_action) (msg->action & 0xff);

    if (group == MSG_GROUP_STATUS) {
        switch (action) {
        case MSG_ACT_BATTERY_LEVEL:
            sprintf(data, "%d", get_power_capacity());
            break;
        case MSG_ACT_BATTERY_CHARGER:
            sprintf(data, "%d", get_jack_charger());
            break;
        case MSG_ACT_USB:
            sprintf(data, "%d", get_jack_usb());
            break;
        case MSG_ACT_EARJACK:
            sprintf(data, "%d", get_jack_earjack());
            break;
        case MSG_ACT_LOCATION:
            qemu_mutex_lock(&mutex_location_data);
            sprintf(data, "%s", location_data);
            qemu_mutex_unlock(&mutex_location_data);
            break;
        default:
            return injector_send(ccli, msg, cmd);
        }
        LOG_TRACE("status : %s\n", data);
        send_status_injector_ntf(MSG_TYPE_SENSOR, 6, action, data);
        return true;
    } else if (msg->data.data && msg->data.len > 0) {
        set_injector_data((char*) msg->data.data);
        return injector_send(ccli, msg, cmd);
    }

    return false;
}

static bool injector_req_guest(void)
{
    send_status_injector_ntf(MSG_TYPE_GUEST, 5, get_emuld_connection(), NULL);
    return true;
}

static bool injector_req_location(ECS_Client* ccli, ECS__InjectorReq* msg, char *cmd)
{
    if (msg->data.data != NULL && msg->data.len > 0) {
        qemu_mutex_lock(&mutex_location_data);
        snprintf(location_data, msg->data.len + 1, "%s", (char*)msg->data.data);
        qemu_mutex_unlock(&mutex_location_data);
        return injector_send(ccli, msg, cmd);
    }

    return false;
}

bool msgproc_injector_req(ECS_Client* ccli, ECS__InjectorReq* msg)
{
    char cmd[11];
    bool ret = false;

    strncpy(cmd, msg->category, sizeof(cmd) - 1);

    if (!strcmp(cmd, MSG_TYPE_SDCARD)) {
        ret = injector_req_sdcard(ccli, msg, cmd);
    } else if (!strcmp(cmd, MSG_TYPE_SENSOR)) {
        ret = injector_req_sensor(ccli, msg, cmd);
    } else if (!strcmp(cmd, MSG_TYPE_GUEST)) {
        ret = injector_req_guest();
    } else if (!strcmp(cmd, MSG_TYPE_LOCATION)) {
        ret = injector_req_location(ccli, msg, cmd);
    } else {
        ret = injector_send(ccli, msg, cmd);
    }

    return ret;
}

void ecs_suspend_lock_state(int state)
{
    int catlen;

    ECS__InjectorReq msg = ECS__INJECTOR_REQ__INIT;
    const char* category = "suspend";

    catlen = strlen(category);
    msg.category = (char*) g_malloc0(catlen + 1);
    memcpy(msg.category, category, catlen);

    msg.group = 5;
    msg.action = state;

    msgproc_injector_req(NULL, &msg);
}

static void send_hds_mount_request(char* list)
{
    int len = 0;
    char token[] = ",";
    char emuld_data [OUT_BUF_SIZE];
    char* id;
    char* host;
    char* guest;

    LOG_INFO("handling mount request: %s\n", list);

    id = strtok(list, token);
    if (id == NULL) {
        LOG_SEVERE("cannot send mount request because of id\n");
        return;
    }

    host = strtok(NULL, token);
    if (host == NULL) {
        LOG_SEVERE("cannot send mount request because of host\n");
        return;
    }

    guest = strtok(NULL, token);
    if (guest == NULL) {
        LOG_SEVERE("cannot send mount request because of guest\n");
        return;
    }

    len = snprintf(emuld_data, sizeof(emuld_data), "%s\n%s\n", id, guest);
    send_msg_to_guest(MSG_TYPE_HDS, MSG_GROUP_HDS, HDS_ACTION_MOUNT, emuld_data, len + 1);
}

static void* hds_mount_request_thread(void* args)
{
    char* list = (char*)args;
    char token[] = "\n";
    char* hds_list;

    hds_list = strtok(list, token);
    if (hds_list == NULL) {
        LOG_INFO("no hds mount request\n");
        free(list);
        return NULL;
    }

    send_hds_mount_request(hds_list);

    while((hds_list = strtok(NULL, token)) != NULL) {
        send_hds_mount_request(hds_list);
    }

    free(list);
    return NULL;
}

#define MSG_GROUP_HDS   100
#define DEFAULT_STATIC_HDS_ID   "fsdef0"
static void do_hds(char* cat, type_action action, const char* data)
{
    FsDriverEntry *entry;
    char msg [OUT_BUF_SIZE];
    char *host;
    char *guest;
    char* list;

    LOG_INFO("hds status is %d, %s\n", action, data);
    switch (action) {
        case 0: // get list from devices
            list = get_hds_lists();
            if (strlen(list) == 0) {
                LOG_INFO("none of mount candidates available.\n");
                break;
            }
            qemu_thread_create(&hds_thread_id, "hds_mount", hds_mount_request_thread, (void*)list, QEMU_THREAD_DETACHED);
            break;
        case 99: // add list for default hds
            entry = get_fsdev_fsentry((char*)DEFAULT_STATIC_HDS_ID);
            if (entry == NULL) {
                LOG_SEVERE("cannot find fsdev entry.\n");
                break;
            }

            if (!add_hds_list(DEFAULT_STATIC_HDS_ID, entry->path, DEFAULT_HDS_GUEST_PATH)) {
                LOG_SEVERE("cannot add into hds list.\n");
                break;
            }

            set_hds_attached(DEFAULT_STATIC_HDS_ID, true);
            data = DEFAULT_STATIC_HDS_ID;

            // pass-through
        case 1: // mount success
            if (data == NULL) {
                LOG_SEVERE("error: hds data is null.\n");
                break;
            }
            host = get_host_path_by_id((char*)data);
            if (host == NULL)
                LOG_SEVERE("get_host_path_by_id failed with %s, %s\n", data, host);
            guest = get_guest_path_by_id((char*)data);
            if (guest == NULL)
                LOG_SEVERE("get_guest_path_by_id failed with %s, %s\n", data, guest);
            snprintf(msg, sizeof(msg), "%s,%s,%s", data, host, guest);
            make_send_device_ntf(cat, MSG_GROUP_HDS, action, msg);
            break;
        case 2: // mount failed.
        case 11: // not exist on the possible path
        case 12: // not a vaild path
            if (data == NULL) {
                LOG_SEVERE("error: hds data is null.\n");
                break;
            }
            remove_hds_list((char*)data);
            do_hotplug(DETACH_HDS, (char*)data, strlen(data) + 1);
            make_send_device_ntf(cat, MSG_GROUP_HDS, action, (char*)data);
            break;
        case 3: // unmount success
            if (data == NULL) {
                LOG_SEVERE("error: hds data is null.\n");
                break;
            }
            do_hotplug(DETACH_HDS, (char*)data, strlen(data) + 1);
            make_send_device_ntf(cat, MSG_GROUP_HDS, action, (char*)data);
            break;
        case 4: // unmount failed.
            if (data == NULL) {
                LOG_SEVERE("error: hds data is null.\n");
                break;
            }
            make_send_device_ntf(cat, MSG_GROUP_HDS, action, (char*)data);
            break;
        default:
            LOG_SEVERE("unknown action: %s.\n", action);
            break;
    }
}

static bool do_push_package(char* cmd)
{
    char buf[MAX_PKGS_LIST];
    FILE* fp = popen(cmd, "r");
    if (fp == NULL) {
        LOG_SEVERE("Failed to popen push packages\n");
        return false;
    }

    memset(buf, 0, sizeof(buf));
    while(fgets(buf, sizeof(buf), fp) != NULL) {
        LOG_INFO("[pkgs]%s\n", buf);
        if (!strncmp(buf, "error", 5)){
            pclose(fp);
            return false;
        }
        memset(buf, 0, sizeof(buf));
    }

    pclose(fp);
    return true;
}

static bool push_package(const char* data)
{
    int index = 0;
    int ret = 0;
    char cmd[MAX_PKGS_LIST];
    char token[] = ", ";
#ifndef CONFIG_WIN32
    const char* sdb_path = "../../../../../tools/sdb";
    const char* platform_path = "../../../";
    const char* addon_path = "/emulator-images/add-ons/";
#else
    const char* sdb_path = "..\\..\\..\\..\\..\\tools\\sdb.exe";
    const char* platform_path = "..\\..\\..\\";
    const char* addon_path = "\\emulator-images\\add-ons\\";
#endif
    const char* bin_dir = get_bin_path();

    memset(cmd, 0, sizeof(cmd));

    char* addon = strtok((char*)data, token);

    ret = sprintf(cmd, "%s%s -s emulator-%d push %s%s%s%s%s /opt/usr/apps/tmp/sdk_tools/%s 2>&1",
            bin_dir, sdb_path, get_device_serial_number(),
            bin_dir, platform_path, get_emul_profile(), addon_path, addon,
            addon);
    if (ret < 0) {
        LOG_SEVERE("SDB push command is wrong: %s\n", cmd);
        return false;
    }

    LOG_INFO("[pkgs] SDB push command: %s\n", cmd);

    if (do_push_package(cmd)) {
        LOG_INFO("[pkgs] SDB push SUCCESS\n");
        return true;
    }

    /*
     * FIXME: unnecessary sdb connection waiting sleep.
     *        If SDB runs faster, it should be changed/removed.
     */
    while(!get_sdb_connection() && index != MAX_SDB_TRIAL) {
        LOG_INFO("[pkgs] Waiting SDB connection...%d\n", index + 1);
#ifdef CONFIG_WIN32
        Sleep(SLEEP_WAIT_SDB);
#else
        usleep(SLEEP_WAIT_SDB * 1000);
#endif
        index++;
    }

    index = 0;
#ifdef CONFIG_WIN32
    Sleep(SLEEP_WAIT_SDB);
#else
    usleep(SLEEP_WAIT_SDB * 1000);
#endif

    while(index != MAX_SDB_TRIAL) {
        if (do_push_package(cmd)) {
            LOG_INFO("[pkgs] SDB push SUCCESS.\n");
            return true;
        }
        LOG_INFO("[pkgs] Try to send package ...%d\n", index + 1);
        index++;
#ifdef CONFIG_WIN32
        Sleep(SLEEP_CONNECT_SDB);
#else
        usleep(SLEEP_CONNECT_SDB * 1000);
#endif
    }

    return false;
}

static void show_error_popup(char* data)
{
    char fail_msg[MAX_PKGS_LIST];
    char token[] = ", ";
    char* addon = strtok(data, token);

    memset(fail_msg, 0, sizeof(fail_msg));
    strcpy(fail_msg, "Extra package installation is failed.\n");
    strcat(fail_msg, addon);
    strcat(fail_msg, " must be installed MANUALLY!");

    start_simple_client(fail_msg);
}

static void* push_pkgs_thread(void* args)
{
    char* pkg_data = (char*)args;
    char* data = strdup(pkg_data);
    if (pkg_data == NULL || data == NULL) {
        LOG_SEVERE("pkg data strdup is failed.\n");
        return NULL;
    }

    if (!push_package(pkg_data)) {
        LOG_SEVERE("file upload is failed. %s\n", data);
        show_error_popup(data);
        free(pkg_data);
        free(data);
        return NULL;
    }

    // request to install rpms
    LOG_INFO("[pkgs] Request to install : %s\n", data);
    send_msg_to_guest(MSG_TYPE_PACKAGE, 0, 2, data, strlen(data) + 1);

    free(pkg_data);
    free(data);

    return NULL;
}

static void do_package(char* cat, type_action action, const char* data)
{
    if (data == NULL || strlen(data) <= 0) {
        LOG_SEVERE("data is corrupted.\n");
        return;
    }

    if (action == 1) {
        LOG_INFO("[pkgs] Already installed: %s\n", data);
    } else if (action == 2) {
        LOG_INFO("[pkgs] Needed to install: %s\n", data);
        char* pkgs = g_malloc0(MAX_PKGS_LIST);
        strncpy(pkgs, data, MAX_PKGS_LIST - 1);
        qemu_thread_create(&sdb_thread_id, "sdb_push", push_pkgs_thread, (void*)pkgs, QEMU_THREAD_DETACHED);
    } else if (action == 3) {
        LOG_INFO("[pkgs] Package Installation Success: %s\n", data);
    } else if (action == 4) {
        LOG_INFO("[pkgs] Package Installation Failed: %s\n", data);
        show_error_popup((char*)data);
    } else {
        LOG_SEVERE("unknown pkgs action: %d\n", action);
    }
}

static bool injector_req_handle(char* cat, type_action action, const char* data)
{
    int state = 0;
    if (!strcmp(cat, "suspend")) {
        state = ecs_get_suspend_state();
        LOG_INFO("send suspend lock state : %d\n", state);
        ecs_suspend_lock_state(state);
        return true;
    } else if (!strcmp(cat, "boot")) {
        LOG_INFO("emulator booting done.\n");
        set_emulator_condition(BOOT_COMPLETED);
        return true;
    } else if (!strcmp(cat, MSG_TYPE_GUEST)) {
        LOG_INFO("emuld connection is %d\n", action);
        set_emuld_connection(action);
    } else if (!strcmp(cat, "hds")) {
        do_hds(cat, action, data);
        return true;
    } else if (!strcmp(cat, MSG_TYPE_PACKAGE)) {
        do_package(cat, action, data);
        return true;
    } else if (!strcmp(cat, MSG_TYPE_GUESTIP)) {
        if (data != NULL && strlen(data) > 0) {
            LOG_INFO("guest ip: %s\n", data);
            set_emul_guest_ip((char*)data);
        } else {
            LOG_SEVERE("guest ip is null!\n");
        }
        return true;
    }
    return false;
}

bool send_injector_ntf(const char* data, const int len)
{
    type_length length = 0;
    type_group group = 0;
    type_action action = 0;

    const int catsize = 10;
    char cat[catsize + 1];
    memset(cat, 0, catsize + 1);

    read_val_str(data, cat, catsize);
    read_val_short(data + catsize, &length);
    read_val_char(data + catsize + 2, &group);
    read_val_char(data + catsize + 2 + 1, &action);

    const char* ijdata = (data + catsize + 2 + 1 + 1);

    if (!is_ecs_running()) {
        LOG_SEVERE("ECS is not running.\n");
        return false;
    }

    if (injector_req_handle(cat, action, ijdata)) {
        return true;
    }

    LOG_TRACE("<< header cat = %s, length = %d, action=%d, group=%d\n", cat, length,action, group);

    ECS__Master master = ECS__MASTER__INIT;
    ECS__InjectorNtf ntf = ECS__INJECTOR_NTF__INIT;

    ntf.category = (char*) g_malloc(catsize + 1);
    strncpy(ntf.category, cat, 10);

    ntf.length = length;
    ntf.group = group;
    ntf.action = action;

    if (length > 0)
    {
        ntf.has_data = 1;

        ntf.data.data = g_malloc(length);
        ntf.data.len = length;
        memcpy(ntf.data.data, ijdata, length);
    }

    master.type = ECS__MASTER__TYPE__INJECTOR_NTF;
    master.injector_ntf = &ntf;

    pb_to_all_clients(&master);

    if (ntf.data.len > 0)
    {
        g_free(ntf.data.data);
    }

    g_free(ntf.category);

    return true;
}

