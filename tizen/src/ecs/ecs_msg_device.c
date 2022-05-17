/* Emulator Control Server
 *
 * Copyright (c) 2013 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  Chulho Song     <ch81.song@samsung.com>
 *  Jinhyung Choi   <jinh0.choi@samsung.com>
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

#include "emulator_common.h"
#include "qemu/option.h"
#include "qapi/error.h"
#include "net/slirp.h"
#include "monitor/qdev.h"
#include "hw/virtio/maru_virtio_sensor.h"
#include "hw/virtio/maru_virtio_nfc.h"

#include "util/ui_operations.h"
#include "ecs.h"
#include "emul_state.h"
#include "ecs_sensor.h"
#include "ecs_hds.h"
#include "ecs_sdcard.h"
#if defined(CONFIG_LIBAV)
#include "ecs_tuner.h"
#endif
#include "debug_ch.h"
MULTI_DEBUG_CHANNEL(qemu, ecs);

static void msgproc_device_ans(ECS_Client *ccli, const char *category, bool succeed, const char *data)
{
    if (ccli == NULL) {
        return;
    }
    int catlen = 0;
    ECS__Master master = ECS__MASTER__INIT;
    ECS__DeviceAns ans = ECS__DEVICE_ANS__INIT;

    LOG_TRACE("device ans - category : %s, succed : %d\n", category, succeed);

    catlen = strlen(category);
    ans.category = (char *) g_malloc0(catlen + 1);
    memcpy(ans.category, category, catlen);

    ans.errcode = !succeed;

    if (data != NULL) {
        ans.length = strlen(data);

        if (ans.length > 0) {
            ans.has_data = 1;
            ans.data.data = g_malloc(ans.length);
            ans.data.len = ans.length;
            memcpy(ans.data.data, data, ans.length);
            LOG_TRACE("data = %s, length = %hu\n", data, ans.length);
        }
    }

    master.type = ECS__MASTER__TYPE__DEVICE_ANS;
    master.device_ans = &ans;

    pb_to_all_clients(&master);

    g_free(ans.category);
}

static void send_target_image_information(ECS_Client *ccli)
{
    ECS__Master master = ECS__MASTER__INIT;
    ECS__DeviceAns ans = ECS__DEVICE_ANS__INIT;
    const char *drive_image_file = get_drive_image_file();
    int length = strlen(drive_image_file);

    ans.category = (char *) g_malloc(10 + 1);
    strncpy(ans.category, "info", 10);
    ans.category[10] = 0;
    ans.errcode = 0;
    ans.length = length;
    ans.group = 1;
    ans.action = 1;

    if (length > 0) {
        ans.has_data = 1;

        ans.data.data = g_malloc(length);
        ans.data.len = length;
        memcpy(ans.data.data, drive_image_file, length);

        LOG_INFO("target image path = %s, length = %hu\n", drive_image_file, length);
    }

    master.type = ECS__MASTER__TYPE__DEVICE_ANS;
    master.device_ans = &ans;

    pb_to_single_client(&master, ccli);

    if (ans.data.len > 0) {
        g_free(ans.data.data);
    }

    g_free(ans.category);
}

static void msgproc_device_req_sensor(ECS_Client *ccli, ECS__DeviceReq *msg, char *cmd)
{
    char *data = NULL;
    type_group group = (type_group) (msg->group & 0xff);
    type_action action = (type_action) (msg->action & 0xff);

    if (msg->has_data && msg->data.len > 0) {
        data = (char *) g_malloc0(msg->data.len + 1);
        memcpy(data, msg->data.data, msg->data.len);
    }

    if (group == MSG_GROUP_STATUS) {
        if (action == MSG_ACT_ACCEL) {
            get_sensor_accel();
        } else if (action == MSG_ACT_GYRO) {
            get_sensor_gyro();
        } else if (action == MSG_ACT_MAG) {
            get_sensor_mag();
        } else if (action == MSG_ACT_LIGHT) {
            get_sensor_light();
        } else if (action == MSG_ACT_PROXI) {
            get_sensor_proxi();
        } else if (action == MSG_ACT_PRESSURE) {
            get_sensor_pressure();
        } else if (action == MSG_ACT_UV) {
            get_sensor_uv();
        } else if (action == MSG_ACT_HRM) {
            get_sensor_hrm();
        } else if (action == MSG_ACT_PEDO) {
            get_sensor_pedo();
        }
    } else {
        if (data != NULL) {
            ecs_sensor_set_injector_data(data);
            msgproc_device_ans(ccli, cmd, true, NULL);
        } else {
            LOG_SEVERE("sensor set data is null\n");
        }
    }

    g_free(data);
}

#define MSG_NET_GROUP       0
#define MSG_NET_ACTION      123


static void msgproc_device_req_network(ECS_Client *ccli, ECS__DeviceReq *msg, char *cmd)
{
    char *data = NULL;
    if (msg->has_data && msg->data.len > 0) {
        data = (char *) g_malloc0(msg->data.len + 1);
        memcpy(data, msg->data.data, msg->data.len);
    }

    if (data != NULL) {
        MonitorQMP* mon = ccli->cs->mon;
        LOG_INFO(">>> Network msg: '%s' monitor present: %d\n", data, mon? 1: 0);
        if (mon == NULL) {
            LOG_SEVERE("Network redirection failed, monitor is null.\n");
            goto END;
        }
#ifdef CONFIG_SLIRP        
        if (maru_hostfwd_add(&mon->common,  data) < 0) {
            char ret[2] = {'1', 0};
            LOG_SEVERE("redirect [%s] fail\n", data);
            make_send_device_ntf(cmd, MSG_NET_GROUP, MSG_NET_ACTION, ret);
        } else {
            LOG_INFO("redirect [%s] success\n", data);
        }
#endif
    } else {
        LOG_SEVERE("Network redirection data is null.\n");
        return;
    }
END:
    g_free(data);
}

static void msgproc_device_req_tgesture(ECS_Client *ccli, ECS__DeviceReq *msg)
{
    char *data = NULL;
    type_group group = (type_group) (msg->group & 0xff);

    if (msg->has_data && msg->data.len > 0) {
        data = (char *) g_malloc0(msg->data.len + 1);
        memcpy(data, msg->data.data, msg->data.len);
    }

    /* release multi-touch */
    /* TODO: */

    if (data == NULL) {
        LOG_SEVERE("touch gesture data is NULL\n");
        return;
    }

    LOG_TRACE("%s\n", data);

    char token[] = "#";

    if (group == 1) { /* HW key event */
        char *section = strtok(data, token);
        int event_type = atoi(section);

        section = strtok(NULL, token);
        int keycode = atoi(section);

        do_hw_key_event(event_type, keycode);
    } else { /* touch event */
        char *section = strtok(data, token);
        int event_type = atoi(section);

        section = strtok(NULL, token);
        int xx = atoi(section);

        section = strtok(NULL, token);
        int yy = atoi(section);

        section = strtok(NULL, token);
        int zz = atoi(section);

        do_mouse_event(1/* LEFT */, event_type, 0, 0, xx, yy, zz);
    }

    g_free(data);
}

static void msgproc_device_req_input(ECS_Client *ccli, ECS__DeviceReq *msg, char *cmd)
{
    char *data = NULL;
    type_group group = (type_group) (msg->group & 0xff);
    type_action action = (type_action) (msg->action & 0xff);

    if (msg->has_data && msg->data.len > 0) {
        data = (char *) g_malloc0(msg->data.len + 1);
        memcpy(data, msg->data.data, msg->data.len);
    }

    /* cli input */
    LOG_TRACE("receive input message [%s]\n", data);

    if (group == 0) {
        LOG_TRACE("input keycode data : [%s]\n", data);

        char token[] = " ";
        char *section = strtok(data, token);
        int keycode = atoi(section);
        if (action == 1) {
            /* action 1 press */
            do_hw_key_event(KEY_PRESSED, keycode);

        } else if (action == 2) {
            /* action 2 released */
            do_hw_key_event(KEY_RELEASED, keycode);

        } else {
            LOG_SEVERE("unknown action : [%d]\n", (int)action);
        }
    } else if (group == 1) {
        /* spec out */
        LOG_TRACE("input category's group 1 is spec out\n");
    } else {
        LOG_SEVERE("unknown group [%d]\n", (int)group);
    }
    msgproc_device_ans(ccli, cmd, true, NULL);

    g_free(data);
}

static void msgproc_device_req_nfc(ECS_Client *ccli, ECS__DeviceReq *msg)
{
    char *data = NULL;
    type_group group = (type_group) (msg->group & 0xff);

    if (msg->has_data && msg->data.len > 0) {
        data = (char *) g_malloc0(msg->data.len + 1);
        memcpy(data, msg->data.data, msg->data.len);
    }

    if (group == MSG_GROUP_STATUS) {
        get_nfc_data();
    } else {
        if (data != NULL) {
            send_to_nfc(ccli->client_id, ccli->client_type, data, msg->data.len);
        } else {
            LOG_SEVERE("nfc data is null\n");
        }
    }

    g_free(data);
}

#if defined(CONFIG_LIBAV)
static void send_tuner_info(struct tune_info *info)
{
    char data[TUNER_DATA_SIZE] = {0, };
    char cmd[10] = "TUNER_DTV";

    if (strlen(info->map_table_path) < MAX_PATH_LEN) {
        snprintf(data, sizeof(data), "%d:%d:%d:%d:%d:%d:%s", info->is_streaming, info->frequency, info->modulation,
                info->system, info->country, info->playmode, info->map_table_path);
    }

    make_send_device_ntf(cmd, MSG_GROUP_STATUS, STATUS_TUNER, data);
}

static bool msgproc_device_req_tuner(ECS_Client* ccli, ECS__DeviceReq* msg, char * cmd)
{
    char* data = NULL;
    struct tune_info info;
    type_group group = (type_group) (msg->group & 0xff);
    type_action action = (type_action) (msg->action & 0xff);

    if (msg->has_data && msg->data.len > 0)
    {
        data = (char*) g_malloc0(msg->data.len + 1);
        memcpy(data, msg->data.data, msg->data.len);
    }

    LOG_INFO("tuner group: %d, action : %d\n", group, action);

    if (action == TUNER_GET_INFO) {
        if (marutuner_get_tuned_info(&info) < 0) {
            LOG_TRACE("tuner : Not tuned yet\n");
            info.is_streaming = false;
            info.frequency = 0;
            info.modulation = 13;
            info.playmode = 1;
        } else {
            LOG_TRACE(" tuner : current tune - freq:%ld  mod:%d  is_stream:%s playmode:%d\n",
                    (long int)info.frequency, info.modulation, info.is_streaming?"on":"off",
                    info.playmode);
        }
        LOG_TRACE("ts_path:%s\n",info.map_table_path);
        send_tuner_info(&info);
    } else if (action == TUNER_STILL_INFO) {
        char token[] = ":";
        char *section = strtok(data, token);
        int still_on = atoi(section);

        LOG_TRACE("tuner : Still image : %d \n", still_on);
        marutuner_switch_playmode(0, still_on);
    } else if (action == TUNER_CHANGE_CONF) {
        //call change file function
        char *path = data;
        if (path != NULL) {
            marutuner_set_table_file(path);
            LOG_TRACE("tuner : change configuration file : %s \n", data);
        } else {
            LOG_TRACE("tuner : path is NULL");
        }

    } else {
        char token[] = ":";
        char *section = strtok(data, token);
        info.is_streaming = atoi(section);

        section = strtok(NULL, token);
        info.frequency = (uint32_t)atoi(section);

        section = strtok(NULL, token);
        info.modulation = (fe_modulation_t)atoi(section);
        LOG_TRACE("tuner : antenna=%d, freq=%d, mod=%d",
                info.is_streaming, info.frequency, info.modulation);

        if (action == TUNER_CHANGE_INFO) {
            //FIXME use proper devnum value after implementing dual tuner configure is done
            marutuner_toggle_stream(0, &info, info.is_streaming);
        } else if (action == TUNER_CHANGE_FILE) {
            //FIXME use proper devnum value after implementing dual tuner configure is done
            marutuner_switch_ts(0, &info);
        }
    }

    if (data) {
        g_free(data);
    }
    return true;
}
#endif

#ifndef CONFIG_EXTENSION_PATH
bool msgproc_device_req_ext(ECS_Client *ccli, ECS__DeviceReq *msg)
{
    return false;
}
#endif

bool msgproc_device_req(ECS_Client *ccli, ECS__DeviceReq *msg)
{
    char cmd[10];
    memset(cmd, 0, 10);

    if(strlen(msg->category) > 10) {
        return false;
    }
    strncpy(cmd, msg->category, sizeof(cmd));

    LOG_TRACE(">> device_req: header = cmd = %s, length = %d, action=%d, group=%d\n",
            cmd, msg->length, msg->action, msg->group);

    if (!strcmp(cmd, MSG_TYPE_SENSOR)) {
        msgproc_device_req_sensor(ccli, msg, cmd);
    } else if (!strcmp(cmd, "Network")) {
        if (msg->action == MSG_ACT_NETBRIDGE) {
            make_send_device_ntf(cmd, is_netclient_tap_attached(), msg->action, NULL);
        } else {
            LOG_SEVERE("unsupported action value: %d\n", msg->action);
        }
        msgproc_device_req_network(ccli, msg, cmd);
    } else if (!strcmp(cmd, "TGesture")) {
        msgproc_device_req_tgesture(ccli, msg);
    } else if (!strcmp(cmd, "info")) {
        /* check to emulator target image path */
        send_target_image_information(ccli);
    } else if (!strcmp(cmd, "hds")) {
#ifdef CONFIG_VIRTFS
        msgproc_device_req_hds(ccli, msg, cmd);
#endif
    } else if (!strcmp(cmd, "input")) {
        msgproc_device_req_input(ccli, msg, cmd);
    } else if (!strcmp(cmd, "vminfo")) {
        gchar vminfo[128];
        g_snprintf(vminfo, sizeof(vminfo) - 1, "%s %s %s",
                get_vm_name(), get_profile_name(), get_platform_version());
        msgproc_device_ans(ccli, cmd, true, vminfo);
    } else if (!strcmp(cmd, MSG_TYPE_CAP)) {
        const char* cap = ecs_get_device_capabilities();
        make_send_device_ntf(cmd, MSG_GROUP_STATUS, 0, (char*)cap);
    } else if (!strcmp(cmd, "nfc")) {
        msgproc_device_req_nfc(ccli, msg);
    } else if (!strcmp(cmd, "sdcard")) {
        handle_sdcard((char *)msg->data.data, msg->data.len);
    #if defined(CONFIG_LIBAV)
    } else if (!strcmp(cmd, CMD_TUNER)) {
        msgproc_device_req_tuner(ccli, msg, cmd);
    #endif
    } else if (msgproc_device_req_ext(ccli, msg)) {
        LOG_INFO("Extension request. cmd [%s]\n", cmd);
    } else {
        LOG_SEVERE("unknown cmd [%s]\n", cmd);
    }

    return true;
}

bool send_device_ntf(const char *data, const int len)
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

    const char *ijdata = (data + catsize + 2 + 1 + 1);

    LOG_TRACE("<< header cat = %s, length = %d, action=%d, group=%d\n", cat, length, action, group);

    ECS__Master master = ECS__MASTER__INIT;
    ECS__DeviceNtf ntf = ECS__DEVICE_NTF__INIT;

    ntf.category = (char *) g_malloc(catsize + 1);
    strncpy(ntf.category, cat, catsize);
    ntf.category[catsize] = 0;


    ntf.length = length;
    ntf.group = group;
    ntf.action = action;

    if (length > 0) {
        ntf.has_data = 1;

        ntf.data.data = g_malloc(length);
        ntf.data.len = length;
        memcpy(ntf.data.data, ijdata, length);

        LOG_TRACE("data = %s, length = %hu\n", ijdata, length);
    }

    master.type = ECS__MASTER__TYPE__DEVICE_NTF;
    master.device_ntf = &ntf;

    pb_to_all_clients(&master);

    if (ntf.data.data && ntf.data.len > 0) {
        g_free(ntf.data.data);
    }

    g_free(ntf.category);

    return true;
}

