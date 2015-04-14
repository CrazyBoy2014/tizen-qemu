/*
 * Emulator State Information
 *
 * Copyright (C) 2011 - 2013 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * SeokYeon Hwang <syeon.hwang@samsung.com>
 * MunKyu Im <munkyu.im@samsung.com>
 * GiWoong Kim <giwoong.kim@samsung.com>
 * YeongKyoon Lee <yeongkyoon.lee@samsung.com>
 * HyunJun Son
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


#ifndef __EMUL_STATE_H__
#define __EMUL_STATE_H__


#include "display/maru_finger.h"

#define SUPPORT_LEGACY_ARGS
#define MAX_ADDR_LEN    256
#define MAX_PORT_LEN    256

#define MAX_HDS_PATH    256
#define MAX_PROFILE     256

enum {
    RESET = 0,
    BOOT_COMPLETED = 1,
};

/* keep it consistent with emulator-skin definition */
enum {
    HARD_KEY_HOME = 139,
    HARD_KEY_POWER = 116,
    HARD_KEY_VOL_UP = 115,
    HARD_KEY_VOL_DOWN = 114,
};

/* keep it consistent with emulator-skin definition */
enum {
    MOUSE_DOWN = 1,
    MOUSE_UP = 2,
    MOUSE_DRAG = 3,
    MOUSE_WHEELUP = 4,
    MOUSE_WHEELDOWN = 5,
    MOUSE_MOVE = 6,
    MOUSE_DOUBLECLICK = 7,
    PS2_DOWN = 8,
    PS2_UP = 9,
};

/* keep it consistent with emulator-skin definition */
enum {
    KEY_PRESSED = 1,
    KEY_RELEASED = 2,
};

/* keep it consistent with emulator-skin definition */
enum {
    ROTATION_PORTRAIT = 0,
    ROTATION_LANDSCAPE = 1,
    ROTATION_REVERSE_PORTRAIT = 2,
    ROTATION_REVERSE_LANDSCAPE = 3,
};

enum {
    HOST_CAPSLOCK_KEY = 1,
    HOST_NUMLOCK_KEY = 2,
};

typedef  struct EmulatorConfigInfo {
    bool skin_enable;
    int resolution_w;
    int resolution_h;
    int sdl_bpp;
    bool input_mouse_enable;
    bool input_touch_enable;
    int max_touch_point;
    int vm_base_port;
    int device_serial_number;
    int ecs_port;
    char http_proxy_addr[MAX_ADDR_LEN];
    char http_proxy_port[MAX_PORT_LEN];

    bool tap_enable;
    char guest_ip[16];

    int spice_port;
    int websocket_port;
    char *vm_name;
    char *skin_path;
    bool gpu_accel_enable;
    const char *file_sharing_path;
    const char *vm_ram_size;
    int serial_port;
    const char *vm_data_path;
    /* add here */
} EmulatorConfigInfo;

typedef struct EmulatorConfigState {
    int emulator_condition; //TODO : enum
    int emuld_condition;
    double scale_factor;
    short rotation_type;
    MultiTouchState qemu_mts;
    int qemu_caps_lock;
    int qemu_num_lock;
    /* add here */
    bool hds_attached;
    char hds_path[MAX_HDS_PATH];
    char hds_guest_path[MAX_HDS_PATH];
    char emulator_profile[MAX_PROFILE];
    bool emuld_connection;
    bool sdb_connection;
} EmulatorConfigState;

/* misc */
extern char remote_bin_path[];
#ifdef SUPPORT_LEGACY_ARGS
extern char log_path[];
#endif

char const *get_remote_bin_path(void);
char const *get_bin_path(void);
char const *get_log_path(void);

/* setter */
void set_emul_skin_enable(bool enable);
void set_emul_resolution(int width, int height);
void set_emul_win_scale(double scale);
void set_emul_sdl_bpp(int bpp);
void set_emul_input_mouse_enable(bool on);
void set_emul_input_touch_enable(bool on);
void set_emul_max_touch_point(int cnt);
void set_emul_vm_base_port(int port);
void set_emul_ecs_port(int port);
void set_emul_guest_ip(char *ip);
void set_emul_vm_name(char *vm_name);
void set_emul_skin_path(char *path);
void set_emul_gpu_accel(bool enable);
void set_emul_file_sharing_path(const char *path);
void set_emul_ram_size(const char *size);
void set_emul_vm_data_path(const char *path);

void set_emulator_condition(int state);
void set_emul_rotation(short rotation_type);
void set_emul_caps_lock_state(int state);
void set_emul_num_lock_state(int state);
void set_emul_tap_enable(bool enable);
void set_emul_http_proxy_addr(char *addr);
void set_emul_http_proxy_port(char *port);
void set_emul_hds_attached(bool attached);
void set_emul_hds_path(const char *path);
void set_emul_hds_guest_path(const char *path);
void set_emul_profile(const char *profile);
void set_emuld_connection(bool connected);
void set_sdb_connection(bool connected);

/* getter */
bool get_emul_skin_enable(void);
int get_emul_resolution_width(void);
int get_emul_resolution_height(void);
double get_emul_win_scale(void);
int get_emul_sdl_bpp(void);
bool is_emul_input_mouse_enable(void);
bool is_emul_input_touch_enable(void);
int get_emul_max_touch_point(void);
int get_emul_vm_base_port(void);
int get_device_serial_number(void);
int get_emul_ecs_port(void);
int get_emul_serial_port(void);
char* get_emul_vm_name(void);
int get_emul_spice_port(void);
int get_emul_websocket_port(void);
char* get_emul_skin_path(void);
bool get_emul_gpu_accel(void);
bool get_emul_cpu_accel(void);
const char* get_emul_file_sharing_path(void);
const char* get_emul_ram_size(void);
const char* get_emul_vm_data_path(void);

int get_emulator_condition(void);
short get_emul_rotation(void);
int get_host_lock_key_state(int key);
int get_host_lock_key_state_darwin(int key);
int get_emul_caps_lock_state(void);
int get_emul_num_lock_state(void);
char* get_emul_guest_ip(void);
bool is_emul_tap_enable(void);
char* get_emul_http_proxy_addr(void);
char* get_emul_http_proxy_port(void);

bool get_emul_hds_attached(void);
char* get_emul_hds_path(void);
char* get_emul_hds_guest_path(void);
char* get_emul_profile(void);
bool get_emuld_connection(void);
bool get_sdb_connection(void);

/* multi-touch */
MultiTouchState *get_emul_multi_touch_state(void);
void set_multi_touch_enable(int mode);
int get_multi_touch_enable(void);

#endif /* __EMUL_STATE_H__ */
