/*
 * Emulator Control Server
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

#ifndef __ECS_H__
#define __ECS_H__

#include "ecs_internal.h"

#define COMMANDS_TYPE           "type"
#define COMMANDS_DATA           "data"

#define COMMAND_TYPE_INJECTOR   "injector"
#define COMMAND_TYPE_CONTROL    "control"
#define COMMAND_TYPE_MONITOR    "monitor"
#define COMMAND_TYPE_DEVICE     "device"
#define COMMAND_TYPE_TETHERING  "eventcast"

#define MSG_TYPE_SENSOR         "sensor"
#define MSG_TYPE_LOCATION       "location"
#define MSG_TYPE_NFC            "nfc"
#define MSG_TYPE_SIMUL_NFC      "simul_nfc"
#define MSG_TYPE_SDCARD         "sdcard"
#define MSG_TYPE_GUEST          "guest"
#define MSG_TYPE_GUESTIP        "guest_ip"
#define MSG_TYPE_HDS            "hds"
#define MSG_TYPE_PACKAGE        "package"
#define MSG_TYPE_SYSTEM         "system"
#define MSG_TYPE_CAP            "cap"
#define MSG_TYPE_CLIPBOARD      "clipboard"

#define GROUP_CLIPBOARD_END                   0
#define GROUP_CLIPBOARD_CONTINUE              1
#define ACTION_CLIPBOARD_TEXT                  0
#define ACTION_CLIPBOARD_UNICODETEXT           1

#define MSG_GROUP_STATUS        15

#define NFC_MAX_BUF_SIZE  4096

typedef struct nfc_msg_info {
    unsigned char client_id;
    unsigned char client_type;
    uint32_t use;
    unsigned char buf[NFC_MAX_BUF_SIZE];
} nfc_msg_info;

int start_ecs(void);
bool is_ecs_running(void);

bool send_msg_to_guest(const char *cmd, int group, int action,
                       char *data, int data_len);

/* System request */
enum ecs_system_action {
    ECS_SYSTEM_ACTION_FORCE_CLOSE,
    ECS_SYSTEM_ACTION_REBOOT
};

void send_shutdown_request(int action);

void make_send_device_ntf(char *cmd, int group, int action, char *data);
void make_send_injector_ntf(char *cmd, int group, int action, const char *data, size_t len);

bool send_injector_ntf(const char *data, const int len);
bool send_monitor_ntf(const char *data, const int len);
bool send_device_ntf(const char *data, const int len);
bool send_nfc_ntf(struct nfc_msg_info *msg);

/* Suspend-resume */
#define SUSPEND_LOCK   1
#define SUSPEND_UNLOCK 0
int ecs_get_suspend_state(void);
void ecs_set_suspend_state(int state);
void ecs_suspend_lock_state(int state);

/* Device capabilities check */
const char* ecs_get_device_capabilities(void);
void ecs_set_device_capabilities(const char* cap);

#endif /* __ECS_H__ */
