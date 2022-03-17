/*
 * Emulator Control Server - internal
 *
 * Copyright (c) 2016 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  Chulho Song     <ch81.song@samsung.com>
 *  Jinhyung Choi   <jinh0.choi@samsung.com>
 *  SeokYeon Hwang  <syeon.hwang@samsung.com>
 *  Sangho Park     <sangho.p@samsung.com>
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

#ifndef __ECS_INTERNAL_H__
#define __ECS_INTERNAL_H__

#ifdef CONFIG_LINUX
#include <sys/epoll.h>
#endif

#include "qemu/queue.h"
#include "qemu-common.h"
#include "qapi/qmp/qerror.h"
#include "ecs-json-streamer.h"
#include "genmsg/ecs.pb-c.h"
#include "genmsg/ecs_ids.pb-c.h"
#include "ecs_sensor.h"

#define TIMER_ALIVE_S           60
#define TYPE_DATA_SELF          "self"

#define OUT_BUF_SIZE    4096
#define READ_BUF_LEN    4096
#define MAX_ID_SIZE     255
#define MAX_INJECTOR_REQ_DATA 128

enum message_action {
    MSG_ACT_BATTERY_LEVEL = 100,
    MSG_ACT_BATTERY_CHARGER = 101,
    MSG_ACT_USB = 102,
    MSG_ACT_EARJACK = 103,
    MSG_ACT_RSSI = 104,
    MSG_ACT_ACCEL = 110,
    MSG_ACT_GYRO = 111,
    MSG_ACT_MAG = 112,
    MSG_ACT_LIGHT = 113,
    MSG_ACT_PROXI = 114,
    MSG_ACT_MOTION = 115,
    MSG_ACT_PRESSURE = 116,
    MSG_ACT_UV = 117,
    MSG_ACT_HRM = 118,
    MSG_ACT_PEDO = 119,
    MSG_ACT_LOCATION = 120,
    MSG_ACT_NETBRIDGE = 123
};

enum injector_level {
    level_accel = 1,
    level_proxi = 2,
    level_light = 3,
    level_gyro = 4,
    level_geo = 5,
    level_battery = 8,
    level_earjack = 9,
    level_usb= 10,
    level_tilt = 12,
    level_magnetic = 13,
    level_pressure = 20,
    level_uv = 21,
    level_hrm = 22,
    level_pedo = 23,
};

typedef struct sbuf {
    int _netlen;
    int _use;
    char _buf[OUT_BUF_SIZE];
} sbuf;

typedef struct mon_fd_t mon_fd_t;
struct mon_fd_t {
    char *name;
    int fd;
    QLIST_ENTRY(mon_fd_t) next;
};

typedef struct EcsMonitor {
    int suspend_cnt;
    uint8_t outbuf[OUT_BUF_SIZE];
    int outbuf_index;
    void *password_opaque;
    Error *error;
    QLIST_HEAD(, mon_fd_t) fds;
    QLIST_ENTRY(EcsMonitor) entry;
}EcsMonitor;

#define MAX_EVENTS  1000
#define MAX_FD_NUM  300
typedef struct ECS_State {
    int listen_fd;
#ifdef CONFIG_LINUX
    int epoll_fd;
    struct epoll_event events[MAX_EVENTS];
#else
    fd_set reads;
#endif
    int is_unix;
    int ecs_running;
    QEMUTimer *alive_timer;
    EcsMonitor *mon;
} ECS_State;

#define TYPE_NONE       0x00
#define TYPE_ECP        0x01
#define TYPE_SIMUL_NFC  0x02

typedef struct ECS_Client {
    int client_fd;
    unsigned char client_id;
    unsigned char client_type;
    int keep_alive;
    const char *type;

    sbuf sbuf;

    ECS_State *cs;
    ECSJSONMessageParser parser;
    QTAILQ_ENTRY(ECS_Client) next;
}ECS_Client;

#define MAX_CATEGORY_LEN        10
typedef unsigned short  type_length;
typedef unsigned char   type_group;
typedef unsigned char   type_action;

int parse_val(const char *buff, unsigned char data, char *parsbuf);
int get_parse_val(const char *buf, char *tmp);

void read_val_short(const char *data, unsigned short *ret_val);
void read_val_char(const char *data, unsigned char *ret_val);
void read_val_str(const char *data, char *ret_val, int len);
void print_binary(const char *data, const int len);

bool msgproc_injector_req(ECS_Client *ccli, ECS__InjectorReq *msg);
bool msgproc_monitor_req(ECS_Client *ccli, ECS__MonitorReq *msg);
bool msgproc_device_req(ECS_Client *ccli, ECS__DeviceReq *msg);
bool msgproc_device_req_ext(ECS_Client *ccli, ECS__DeviceReq *msg);
bool msgproc_nfc_req(ECS_Client *ccli, ECS__NfcReq *msg);
void msgproc_keepalive_ans(ECS_Client *ccli, ECS__KeepAliveAns *msg);
bool msgproc_eventcast_req(ECS_Client *ccli, ECS__EventCastReq *msg);

ECS_Client *find_client(unsigned char id, unsigned char type);

bool ntf_to_injector(const char *data, const int len);
bool ntf_to_control(const char *data, const int len);
bool ntf_to_monitor(const char *data, const int len);

bool pb_to_all_clients(ECS__Master *master);
bool pb_to_single_client(ECS__Master *master, ECS_Client *clii);

void send_to_single_client(ECS_Client *clii, const char *data, const int len);
bool send_to_all_client(const char *data, const int len);
void send_to_client(int fd, const char *data, const int len);

void ecs_client_close(ECS_Client *clii);
int ecs_write(int fd, const uint8_t *buf, int len);
void ecs_make_header(QDict *obj, type_length length, type_group group, type_action action);


/* EcsMonitor */
void ecs_handle_qmp_command(void *opaque, QObject *req, Error *err);

#endif /* __ECS_INTERNAL_H__ */
