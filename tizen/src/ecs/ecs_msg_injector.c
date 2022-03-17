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

#include <string.h>
#include <stdlib.h>

#include "qemu/osdep.h"
#include "qemu-common.h"
#include "qemu/error-report.h"
#include "qemu/thread.h"

#include "hw/virtio/maru_virtio_vmodem.h"
#include "hw/virtio/maru_virtio_evdi.h"
#include "hw/virtio/maru_virtio_jack.h"
#include "hw/virtio/maru_virtio_power.h"

#include "emul_state.h"
#include "ecs_hds.h"
#include "ecs_sensor.h"
#include "debug_ch.h"
#include "util/osutil.h"
#include "util/exported_strings.h"

MULTI_DEBUG_CHANNEL(qemu, ecs);

#define MAX_PKGS_LIST       1024
#define MAX_SDB_TRIAL       10
#define SLEEP_WAIT_SDB      500  /* ms */
#define SLEEP_CONNECT_SDB   1000 /* ms */

static QemuThread sdb_thread_id;

extern QemuMutex mutex_location_data;
static char location_data[MAX_INJECTOR_REQ_DATA];

static void msgproc_injector_ans(ECS_Client *ccli, const char *category, bool succeed)
{
    if (ccli == NULL) {
        return;
    }
    int catlen = 0;
    ECS__Master master = ECS__MASTER__INIT;
    ECS__InjectorAns ans = ECS__INJECTOR_ANS__INIT;

    LOG_TRACE("injector ans - category : %s, succed : %d\n", category, succeed);

    catlen = strlen(category);
    ans.category = (char *) g_malloc0(catlen + 1);
    memcpy(ans.category, category, catlen);

    ans.errcode = !succeed;
    master.type = ECS__MASTER__TYPE__INJECTOR_ANS;
    master.injector_ans = &ans;

    pb_to_single_client(&master, ccli);

    g_free(ans.category);
}

static bool injector_send(ECS_Client *ccli, ECS__InjectorReq *msg, char *cmd)
{
    int sndlen = 15; /* HEADER(CMD + LENGTH + GROUP + ACTION) + 1 */
    const char *msg_data;
    char *sndbuf;
    bool ret = false;
    type_group group;

    group = (type_group) (msg->group & 0xff);

    if (msg->has_data && msg->data.data && msg->data.len > 0) {
        sndlen += msg->data.len;
    }

    sndbuf = (char *) g_malloc0(sndlen);
    if (!sndbuf) {
        msgproc_injector_ans(ccli, cmd, false);
        return false;
    }

    memcpy(sndbuf, cmd, 10);
    memcpy(sndbuf + 10, &msg->length, 2);
    memcpy(sndbuf + 12, &msg->group, 1);
    memcpy(sndbuf + 13, &msg->action, 1);

    if (msg->has_data && msg->data.data && msg->data.len > 0) {
        msg_data = (const char *)msg->data.data;
        memcpy(sndbuf + 14, msg_data, msg->data.len);
        LOG_TRACE(">> print len = %zd, data\" %s\"\n", msg->data.len, msg_data);
    }

    if (strcmp(cmd, "telephony") == 0) {
        LOG_TRACE("telephony msg >>\n");
        ret = send_to_vmodem(route_ij, sndbuf, sndlen);
    } else {
        LOG_TRACE("evdi msg >> %s\n", cmd);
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

static void send_status_injector_ntf(const char *cmd, int cmdlen, int act, char *on)
{
    int msglen = 0, datalen = 0;
    type_length length  = 0;
    type_group group = MSG_GROUP_STATUS;
    type_action action = act;

    if (cmd == NULL || cmdlen > 10) {
        return;
    }

    if (on == NULL) {
        msglen = 14;
    } else {
        datalen = strlen(on);
        length  = (unsigned short)datalen;

        msglen = datalen + 15;
    }

    char *status_msg = (char *) malloc(msglen);
    if (!status_msg) {
        return;
    }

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

static void set_battery_data(int len, const char *data)
{
    char tmp[MAX_INJECTOR_REQ_DATA];
    int id = 0, status = 0, level = 0;

    /* remove item size */
    len += get_parse_val(data + len, tmp);

    /* id */
    len += get_parse_val(data + len, tmp);
    id = atoi(tmp);

    /* status */
    len += get_parse_val(data + len, tmp);
    status = atoi(tmp);

    if (id == 1) {
        set_power_capacity(status);
        if (status == 100) {
            set_power_charge_full(1);
        } else {
            set_power_charge_full(0);
        }
    } else if (id == 2) {
        level = get_power_capacity();
        set_jack_charger(status);
        if (level != 100 && status == 1) {
            set_power_charge_now(1);
        } else {
            set_power_charge_now(0);
        }
    }
}

static void set_earjack_data(int len, const char *data)
{
    char tmpbuf[MAX_INJECTOR_REQ_DATA];
    int x;

    len += get_parse_val(data + len, tmpbuf);
    len += get_parse_val(data + len, tmpbuf);

    x = atoi(tmpbuf);

    set_jack_earjack(x);
}

static void set_usb_data(int len, const char *data)
{
    char tmpbuf[MAX_INJECTOR_REQ_DATA];
    int x;

    len += get_parse_val(data + len, tmpbuf);
    len += get_parse_val(data + len, tmpbuf);

    x = atoi(tmpbuf);

    set_jack_usb(x);
}

static void ecs_device_set_injector_data(const char *data)
{
    char tmpbuf[MAX_INJECTOR_REQ_DATA];
    int len = get_parse_val(data, tmpbuf);

    switch (atoi(tmpbuf)) {
    case level_battery:
        set_battery_data(len, data);
        break;
    case level_earjack:
        set_earjack_data(len, data);
        break;
    case level_usb:
        set_usb_data(len, data);
        break;
    default:
        break;
    }
}

static bool injector_req_sensor(ECS_Client *ccli, ECS__InjectorReq *msg, char *cmd)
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
            snprintf(data, sizeof(data), "%d", get_power_capacity());
            break;
        case MSG_ACT_BATTERY_CHARGER:
            snprintf(data, sizeof(data), "%d", get_jack_charger());
            break;
        case MSG_ACT_USB:
            snprintf(data, sizeof(data), "%d", get_jack_usb());
            break;
        case MSG_ACT_EARJACK:
            snprintf(data, sizeof(data), "%d", get_jack_earjack());
            break;
        case MSG_ACT_LOCATION:
            qemu_mutex_lock(&mutex_location_data);
            snprintf(data, sizeof(data), "%s", location_data);
            qemu_mutex_unlock(&mutex_location_data);
            break;
        default:
            return injector_send(ccli, msg, cmd);
        }
        LOG_TRACE("status : %s\n", data);
        send_status_injector_ntf(MSG_TYPE_SENSOR, 6, action, data);
        return true;
    } else if (msg->data.data && msg->data.len > 0) {
        ecs_sensor_set_injector_data((char *) msg->data.data);
        ecs_device_set_injector_data((char *) msg->data.data);
        return injector_send(ccli, msg, cmd);
    }

    return false;
}

static bool injector_req_guest(void)
{
    send_status_injector_ntf(MSG_TYPE_GUEST, 5, get_emuld_connection(), NULL);
    return true;
}

static bool injector_req_location(ECS_Client *ccli, ECS__InjectorReq *msg, char *cmd)
{
    if (msg->data.data != NULL && msg->data.len > 0) {
        qemu_mutex_lock(&mutex_location_data);
        snprintf(location_data, msg->data.len + 1, "%s", (char *)msg->data.data);
        qemu_mutex_unlock(&mutex_location_data);
        return injector_send(ccli, msg, cmd);
    }

    return false;
}

bool msgproc_injector_req(ECS_Client *ccli, ECS__InjectorReq *msg)
{
    char cmd[11];
    bool ret = false;

    strncpy(cmd, msg->category, sizeof(cmd) - 1);

    if (!strcmp(cmd, MSG_TYPE_SENSOR)) {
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
    const char *category = "suspend";

    catlen = strlen(category);
    msg.category = (char *) g_malloc0(catlen + 1);
    memcpy(msg.category, category, catlen);

    msg.group = 5;
    msg.action = state;

    msgproc_injector_req(NULL, &msg);
}

static bool do_execute_command(char *cmd)
{
    char buf[MAX_PKGS_LIST];
    FILE *fp = popen(cmd, "r");
    if (fp == NULL) {
        LOG_SEVERE("Failed to popen push packages\n");
        return false;
    }

    memset(buf, 0, sizeof(buf));
    while (fgets(buf, sizeof(buf), fp) != NULL) {
        LOG_INFO("[pkgs]%s\n", buf);
        if (!strncmp(buf, "error", 5)) {
            pclose(fp);
            return false;
        }
        memset(buf, 0, sizeof(buf));
    }

    pclose(fp);
    return true;
}

static bool push_package(const char *data)
{
    int index = 0;
    int ret = 0;
    char cmd[MAX_PKGS_LIST];
    char token[] = ", ";
#ifndef CONFIG_WIN32
    const char *sdb_path = "../../../../../tools/sdb";
    const char *platform_path = "../../../";
    const char *addon_path = "/emulator-images/add-ons/";
#else
    const char *sdb_path = "..\\..\\..\\..\\..\\tools\\sdb.exe";
    const char *platform_path = "..\\..\\..\\";
    const char *addon_path = "\\emulator-images\\add-ons\\";
#endif
    const char *bin_dir = get_bin_path();
    const char *dst_dir;
    if (g_str_has_prefix(get_platform_version(), "tizen-2.")) {
        dst_dir = "/opt/usr/apps/tmp/sdk_tools/";
    } else {
        /*
         * Also, if get_platform_version() is empty,
         * set as the following path.
         */
        dst_dir = "/tmp/.emulator/apps/";
    }

    memset(cmd, 0, sizeof(cmd));

    char *addon = strtok((char *)data, token);
#ifndef CONFIG_WIN32
        ret = snprintf(cmd, sizeof(cmd), "\"%s%s\" -s emulator-%d push \"%s%s%s%s%s\" %s%s 2>&1",
#else
        ret = snprintf(cmd, sizeof(cmd), "cmd /S /C \"\"%s%s\" -s emulator-%d push \"%s%s%s%s%s\" %s%s 2>&1\"",
#endif
            bin_dir, sdb_path, get_vm_device_serial_number(),
            bin_dir, platform_path, get_profile_name(), addon_path, addon,
            dst_dir, addon);
    if (ret < 0) {
        LOG_SEVERE("SDB push command is wrong: %s\n", cmd);
        return false;
    }

    LOG_INFO("[pkgs] SDB push command: %s\n", cmd);

    if (do_execute_command(cmd)) {
        LOG_INFO("[pkgs] SDB push SUCCESS\n");
        return true;
    }

    /*
     * FIXME: unnecessary sdb connection waiting sleep.
     *        If SDB runs faster, it should be changed/removed.
     */
    while (!get_sdb_connection() && index != MAX_SDB_TRIAL) {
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

    while (index != MAX_SDB_TRIAL) {
        if (do_execute_command(cmd)) {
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

static void show_error_popup(char *data)
{
    char fail_msg[MAX_PKGS_LIST];
    char token[] = ", ";
    char *addon = strtok(data, token);

    memset(fail_msg, 0, sizeof(fail_msg));
    strncpy(fail_msg, FAILED_TO_INSTALL_EXTRAPACKAGE_1, strlen(FAILED_TO_INSTALL_EXTRAPACKAGE_1));
    fail_msg[strlen(FAILED_TO_INSTALL_EXTRAPACKAGE_1)] = 0;

    if (addon != NULL && (strlen(addon)+strlen(fail_msg)) < MAX_PKGS_LIST) {
        strncat(fail_msg, addon, strlen(addon) + 1);
    }
    if ((strlen(FAILED_TO_INSTALL_EXTRAPACKAGE_2)+strlen(fail_msg)) < MAX_PKGS_LIST) {
        strncat(fail_msg, FAILED_TO_INSTALL_EXTRAPACKAGE_2, strlen(FAILED_TO_INSTALL_EXTRAPACKAGE_2) + 1);
    }

    error_report("%s", fail_msg);
}

static void set_read_write_mode(void)
{
#ifndef CONFIG_WIN32
    const char *sdb_path = "../../../../../tools/sdb";
#else
    const char *sdb_path = "..\\..\\..\\..\\..\\tools\\sdb.exe";
#endif
    const char *bin_dir = get_bin_path();
    char cmd[MAX_PKGS_LIST];
    int ret = 0;

    memset(cmd, 0, sizeof(cmd));
#ifndef CONFIG_WIN32
    ret = snprintf(cmd, sizeof(cmd), "\"%s%s\" -s emulator-%d  root on",
#else
    ret = snprintf(cmd, sizeof(cmd), "cmd /S /C \"\"%s%s\" -s emulator-%d  root on\"",
#endif
           bin_dir, sdb_path, get_vm_device_serial_number());
    if (ret < 0) {
        LOG_SEVERE("SDB root on command is Wrong : %s\n", cmd);
        return;
    }
    if (!do_execute_command(cmd)) {
        LOG_SEVERE("SDB root on FAILED");
        return;
    }

    memset(cmd, 0, sizeof(cmd));
#ifndef CONFIG_WIN32
    ret = snprintf(cmd, sizeof(cmd), "\"%s%s\" -s emulator-%d  shell \"mount -o remount,rw /\"",
#else
    ret = snprintf(cmd, sizeof(cmd), "cmd /S /C \"\"%s%s\" -s emulator-%d  shell \"mount -o remount,rw /\"\"",
#endif
           bin_dir, sdb_path, get_vm_device_serial_number());
    if (ret < 0) {
        LOG_INFO("SDB mount command is wrong: %s\n", cmd);
        return;
    }
    if (!do_execute_command(cmd)) {
        LOG_INFO("mount FAILED\n");
        return;
    }
}

static void *set_read_mode(void *args)
{
#ifndef CONFIG_WIN32
    const char *sdb_path = "../../../../../tools/sdb";
#else
    const char *sdb_path = "..\\..\\..\\..\\..\\tools\\sdb.exe";
#endif
    const char *bin_dir = get_bin_path();
    char cmd[MAX_PKGS_LIST];
    int ret = 0;

    memset(cmd, 0, sizeof(cmd));
#ifndef CONFIG_WIN32
    ret = snprintf(cmd, sizeof(cmd), "\"%s%s\" -s emulator-%d  shell \"mount -o remount,ro /\"",
#else
    ret = snprintf(cmd, sizeof(cmd), "cmd /S /C \"\"%s%s\" -s emulator-%d  shell \"mount -o remount,ro /\"\"",
#endif
            bin_dir, sdb_path, get_vm_device_serial_number());
    if (ret < 0) {
        LOG_INFO("SDB mount command is wrong: %s\n", cmd);
        return NULL;
    }
    if (!do_execute_command(cmd)) {
        LOG_INFO("mount FAILED\n");
        return NULL;
    }
    memset(cmd, 0, sizeof(cmd));
#ifndef CONFIG_WIN32
    ret = snprintf(cmd, sizeof(cmd), "\"%s%s\"  -s emulator-%d  root off",
#else
    ret = snprintf(cmd, sizeof(cmd), "cmd /S /C \"\"%s%s\"  -s emulator-%d  root off\"",
#endif
           bin_dir, sdb_path, get_vm_device_serial_number());
    if (ret < 0) {
        LOG_SEVERE("SDB root off command is Wrong : %s\n", cmd);
        return NULL;
    }
    if (!do_execute_command(cmd)) {
        LOG_SEVERE("SDB root off FAILED");
        return NULL;
    }
    return NULL;
}

static void *push_pkgs_thread(void *args)
{
    char *pkg_data = (char *)args;
    char *data = strdup(pkg_data);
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

    /*Set read write mode */
    set_read_write_mode();

    /* request to install rpms */
    LOG_INFO("[pkgs] Request to install : %s\n", data);
    send_msg_to_guest(MSG_TYPE_PACKAGE, 0, 2, data, strlen(data) + 1);

    free(pkg_data);
    free(data);

    return NULL;
}

static void do_package(char *cat, type_action action, const char *data)
{
    if (data == NULL || strlen(data) <= 0) {
        LOG_SEVERE("data is corrupted.\n");
        return;
    }

    if (action == 1) {
        LOG_INFO("[pkgs] Already installed: %s\n", data);
    } else if (action == 2) {
        LOG_INFO("[pkgs] Needed to install: %s\n", data);
        char *pkgs = g_malloc0(MAX_PKGS_LIST);
        strncpy(pkgs, data, MAX_PKGS_LIST - 1);
        qemu_thread_create(&sdb_thread_id, "sdb_push", push_pkgs_thread, (void *)pkgs, QEMU_THREAD_DETACHED);
    } else if (action == 3) {
        LOG_INFO("[pkgs] Package Installation Success: %s\n", data);

        /*Set read mode */
        qemu_thread_create(&sdb_thread_id, "sdb_push", set_read_mode, NULL, QEMU_THREAD_DETACHED);

    } else if (action == 4) {
        LOG_INFO("[pkgs] Package Installation Failed: %s\n", data);

        /*Set read mode */
        qemu_thread_create(&sdb_thread_id, "sdb_push", set_read_mode, NULL, QEMU_THREAD_DETACHED);

        show_error_popup((char *)data);
    } else {
        LOG_SEVERE("unknown pkgs action: %d\n", action);
    }
}

static bool injector_req_handle(char *cat, type_action action, const char *data)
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
#ifdef CONFIG_VIRTFS
        msgproc_injector_do_hds(cat, action, data);
        return true;
#else
        LOG_WARNING("VirtFS is not enabled.\n");
        return false;
#endif
    } else if (!strcmp(cat, MSG_TYPE_CAP)) {
        LOG_INFO("set capabilities: %s\n", data);
        ecs_set_device_capabilities(data);
        return true;
    } else if (!strcmp(cat, MSG_TYPE_PACKAGE)) {
        do_package(cat, action, data);
        return true;
    } else if (!strcmp(cat, MSG_TYPE_GUESTIP)) {
        if (data != NULL && strlen(data) > 0) {
            LOG_INFO("guest ip: %s\n", data);
            set_guest_ip((char *)data);
        } else {
            LOG_SEVERE("guest ip is null!\n");
        }
        return true;
    }
    return false;
}

bool send_injector_ntf(const char *data, const int len)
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

    if (!is_ecs_running()) {
        LOG_SEVERE("ECS is not running.\n");
        return false;
    }

    if (injector_req_handle(cat, action, ijdata)) {
        return true;
    }

    LOG_TRACE("<< header cat = %s, length = %d, action=%d, group=%d\n", cat, length, action, group);

    ECS__Master master = ECS__MASTER__INIT;
    ECS__InjectorNtf ntf = ECS__INJECTOR_NTF__INIT;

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
    }

    master.type = ECS__MASTER__TYPE__INJECTOR_NTF;
    master.injector_ntf = &ntf;

    pb_to_all_clients(&master);

    if (ntf.data.len > 0) {
        g_free(ntf.data.data);
    }

    g_free(ntf.category);

    return true;
}

