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

#include "emul_state.h"

#include <libgen.h>
#include "emulator_common.h"

#if defined(CONFIG_LINUX)
#include <X11/XKBlib.h>
extern bool kvm_allowed;
#elif defined(CONFIG_WIN32)
#include <windows.h>
extern bool hax_allowed;
#elif defined(CONFIG_DARWIN)
extern bool hax_allowed;
#endif

#include "sysemu/sysemu.h"
#include "block/block_int.h"
#include "sysemu/block-backend.h"
#include "net/net.h"

#include "emulator_options.h"
#include "skin/maruskin_server.h"
#include "util/new_debug_ch.h"

DECLARE_DEBUG_CHANNEL(emul_state);

static EmulatorConfigInfo _emul_info = {0,};
static EmulatorConfigState _emul_state;

/* misc */
#ifdef SUPPORT_LEGACY_ARGS
// for compatibility
char log_path[PATH_MAX] = { 0, };
#endif

const char *get_bin_path(void)
{
    const char *bin_path = get_variable(KEYWORD_BIN_PATH);
    // guarantee bin_path is not NULL
    if (!bin_path) {
        bin_path = "";
    }
    return bin_path;
}

const char *get_log_path(void)
{
#ifdef SUPPORT_LEGACY_ARGS
    if (log_path[0]) {
        return log_path;
    }
#endif
    const char *log_path = get_variable("log_path");

    // if "log_path" is not exist, make it first.
    if (!log_path) {
        char *vms_path = get_variable("vms_path");
        char *vm_name = get_variable("vm_name");
        if (!vms_path || !vm_name) {
            // we can not specify log path.
            // emulator may not be launched from emulator-manager.
            log_path = "";
        }
        else {
            log_path = g_strdup_printf("%s/%s/logs", vms_path, vm_name);
        }

        set_variable("log_path", log_path, false);
    }

    return log_path;
}


/* start_skin_client or not ? */
void set_emul_skin_enable(bool enable)
{
    _emul_info.skin_enable = enable;
}

bool get_emul_skin_enable(void)
{
    return _emul_info.skin_enable;
}

/* display screen resolution */
void set_emul_resolution(int width, int height)
{
    _emul_info.resolution_w = width;
    _emul_info.resolution_h = height;

    LOG_INFO("emulator graphic resolution : %dx%d\n",
        _emul_info.resolution_w, _emul_info.resolution_h);
}

int get_emul_resolution_width(void)
{
    return _emul_info.resolution_w;
}

int get_emul_resolution_height(void)
{
    return _emul_info.resolution_h;
}

/* sdl bits per pixel */
void set_emul_sdl_bpp(int bpp)
{
    _emul_info.sdl_bpp = bpp;

    if (_emul_info.sdl_bpp != 32) {
        LOG_INFO("sdl bpp : %d\n", _emul_info.sdl_bpp);
    }
}

int get_emul_sdl_bpp(void)
{
    return _emul_info.sdl_bpp;
}

/* mouse device */
void set_emul_input_mouse_enable(bool on)
{
    _emul_info.input_mouse_enable = on;

    if (_emul_info.input_mouse_enable == true) {
        LOG_INFO("set_emul_input_mouse_enable\n");
    }
}

bool is_emul_input_mouse_enable(void)
{
    return _emul_info.input_mouse_enable;
}

/* touchscreen device */
void set_emul_input_touch_enable(bool on)
{
    _emul_info.input_touch_enable = on;

    if (_emul_info.input_touch_enable == true) {
        LOG_INFO("set_emul_input_touch_enable\n");
    }
}

bool is_emul_input_touch_enable(void)
{
    return _emul_info.input_touch_enable;
}

bool is_emul_tap_enable(void)
{
    return _emul_info.tap_enable;
}

void set_emul_tap_enable(bool enable)
{
    LOG_INFO("%s: %s\n", __func__, enable ? "true" : "false");
    _emul_info.tap_enable = enable;
}

bool is_netclient_tap_attached(void)
{
    NetClientState *ncs[MAX_QUEUE_NUM];
    int queues, i;

    queues = qemu_find_net_clients_except(NULL, ncs,
                                          NET_CLIENT_OPTIONS_KIND_NIC,
                                          MAX_QUEUE_NUM);
    for (i = 0; i < queues; ++i) {
        if (ncs[i]->info->type == NET_CLIENT_OPTIONS_KIND_TAP &&
                (ncs[i]->peer->info->type == NET_CLIENT_OPTIONS_KIND_NIC ||
                // for legacy -net option.
                 ncs[i]->peer->info->type == NET_CLIENT_OPTIONS_KIND_HUBPORT)) {
            return true;
        }
    }

    return false;
}

void set_emul_guest_ip(char *ip)
{
    strncpy(_emul_info.guest_ip, ip, strlen(ip));
}

char* get_emul_guest_ip(void)
{
    LOG_INFO("guest ip: %s\n", _emul_info.guest_ip);
    return _emul_info.guest_ip;
}

void set_emul_host_ip(char *kernel_cmdline)
{
#ifdef SUPPORT_LEGACY_ARGS
    char *buf = strstr(kernel_cmdline, HOST_IP_PREFIX);
#else
    char *buf = get_variable("host_ip");
#endif
    if (buf) {
        char buf_host_ip[MAXLEN] = {0,};
        int len = strlen(HOST_IP_PREFIX);
        int i, j;
        int max_len = strlen(buf);
        for(i = len, j = 0; i < max_len; i++) {
            if (buf[i] == ' ' || buf[i] == '\0')
                break;
            buf_host_ip[j++] = buf[i];
        }

        buf_host_ip[j] = '\0';
        LOG_INFO("host_ip: %s\n", buf_host_ip);
        strncpy(_emul_info.host_ip, buf_host_ip, sizeof(_emul_info.host_ip));
    }
}

char* get_emul_host_ip(void)
{
    return _emul_info.host_ip;
}

/* maximum number of touch point */
void set_emul_max_touch_point(int cnt)
{
    if (cnt <= 0) {
        cnt = 1;
    }
    _emul_info.max_touch_point = cnt;

    LOG_INFO("set max touch point : %d\n", cnt);
}

int get_emul_max_touch_point(void)
{
    if (_emul_info.max_touch_point <= 0) {
        set_emul_max_touch_point(1);
    }
    return _emul_info.max_touch_point;
}

/* base port for emualtor vm */
void set_emul_vm_base_port(int port)
{
    _emul_info.vm_base_port = port;
    if (is_emul_tap_enable()) {
        _emul_info.device_serial_number = 26101;
    } else {
        _emul_info.device_serial_number = port + 1;
    }
    _emul_info.ecs_port = port + 3;
    _emul_info.serial_port = port + 4;
    _emul_info.spice_port = port + 5;
}

int get_emul_spice_port(void)
{
    return _emul_info.spice_port;
}

void set_emul_ecs_port(int port)
{
    _emul_info.ecs_port = port;
}

int get_emul_vm_base_port(void)
{
    return _emul_info.vm_base_port;
}

int get_device_serial_number(void)
{
    return _emul_info.device_serial_number;
}

int get_emul_ecs_port(void)
{
    return _emul_info.ecs_port;
}

int get_emul_serial_port(void)
{
    return _emul_info.serial_port;
}

/* current emulator condition */
int get_emulator_condition(void)
{
    return _emul_state.emulator_condition;
}

void set_emulator_condition(int state)
{
    if (state == BOOT_COMPLETED) {
        LOG_INFO("boot completed!\n");
        // TODO:
    } else if (state == RESET) {
        LOG_INFO("reset emulator!\n");

        notify_emul_reset();
    }

    _emul_state.emulator_condition = state;
}

/* emulator window scale */
void set_emul_win_scale(double scale_factor)
{
    if (scale_factor < 0.0 || scale_factor > 2.0) {
        LOG_INFO("scale_factor is out of range : %f\n", scale_factor);
        scale_factor = 1.0;
    }

    _emul_state.scale_factor = scale_factor;
    LOG_INFO("emulator window scale_factor : %f\n", _emul_state.scale_factor);
}

double get_emul_win_scale(void)
{
    return _emul_state.scale_factor;
}

/* emulator rotation */
void set_emul_rotation(short rotation_type)
{
    if (rotation_type < ROTATION_PORTRAIT ||
            rotation_type > ROTATION_REVERSE_LANDSCAPE) {
        LOG_INFO("rotation type is out of range : %d\n", rotation_type);
        rotation_type = ROTATION_PORTRAIT;
    }

    _emul_state.rotation_type = rotation_type;
    LOG_INFO("emulator rotation type : %d\n", _emul_state.rotation_type);
}

short get_emul_rotation(void)
{
    return _emul_state.rotation_type;
}

/* emulator multi-touch */
MultiTouchState *get_emul_multi_touch_state(void)
{
    return &(_emul_state.qemu_mts);
}

void set_multi_touch_enable(int mode)
{
    _emul_state.qemu_mts.multitouch_enable = mode;
}

int get_multi_touch_enable(void)
{
    return _emul_state.qemu_mts.multitouch_enable;
}

/* retrieves the status of the host lock key */
int get_host_lock_key_state(int key)
{
    /* support only capslock, numlock */
#if defined(CONFIG_LINUX)
    unsigned state = 0;
    Display *display = XOpenDisplay((char*)0);
    if (display) {
        XkbGetIndicatorState(display, XkbUseCoreKbd, &state);
    }
    XCloseDisplay(display);

    if (key == HOST_CAPSLOCK_KEY) {
        return (state & 0x01) != 0;
    } else if (key == HOST_NUMLOCK_KEY) {
        return (state & 0x02) != 0;
    }

#elif defined(CONFIG_WIN32)
    if (key == HOST_CAPSLOCK_KEY) {
        return (GetKeyState(VK_CAPITAL) & 1) != 0;
    } else if (key == HOST_NUMLOCK_KEY) {
        return (GetKeyState(VK_NUMLOCK) & 1) != 0;
    }
#elif defined(CONFIG_DARWIN)
    return get_host_lock_key_state_darwin(key);
#endif

    return -1;
}

/* manage CapsLock key state for host keyboard input */
void set_emul_caps_lock_state(int state)
{
    _emul_state.qemu_caps_lock = state;
}

int get_emul_caps_lock_state(void)
{
    return _emul_state.qemu_caps_lock;
}

/* manage NumLock key state for host keyboard input */
void set_emul_num_lock_state(int state)
{
    _emul_state.qemu_num_lock = state;
}

int get_emul_num_lock_state(void)
{
    return _emul_state.qemu_num_lock;
}

/* drive image file */
const char* get_drive_image_file(void)
{
    char *drive_image_file = get_variable("drive_image_file");

    if (drive_image_file) {
        return drive_image_file;
    }

    // we should parse from "drive" parameter.
    // so qemu_main() had to be called before.
    BlockBackend *bb = blk_by_name("drive");
    if (bb) {
        BlockDriverState *bs = blk_bs(bb);
        set_variable("drive_image_file", bs->filename, false);

        return bs->filename;
    }

    // called before device initialized
    // or very weired situation
    LOG_SEVERE("Can not identify main drive image file !!!\n");

    return "";
}

/* vm name */
const char* get_emul_vm_name(void)
{
    const char *vm_name = get_variable("vm_name");

    // if there is no "vm_name" we make it from drive image name.
    if (!vm_name) {
        char *drive_file = g_strdup(get_drive_image_file());
        set_variable("vm_name", basename(drive_file), true);
        g_free(drive_file);

        vm_name = get_variable("vm_name");
    }

    return vm_name;
}

/* http proxy */
const char* get_http_proxy_addr(void)
{
    const char *http_proxy_addr = get_variable("http_proxy_addr");
    if (http_proxy_addr) {
        return http_proxy_addr;
    }

    const char *kernel_cmdline = qemu_opt_get(qemu_get_machine_opts(), "append");

    // kernel cmdline always contains proxy information
    char *buf = g_strstr_len(kernel_cmdline, -1, HTTP_PROXY_PREFIX);
    if (buf) {
        char **token = g_strsplit_set(buf, "= ", 3);
        if (token[0] && token[1] && g_strcmp0(token[1], "")) {
            LOG_INFO("HTTP proxy address : %s\n", token[1]);
            set_variable("http_proxy_addr", token[1], false);
            g_strfreev(token);

            http_proxy_addr = get_variable("http_proxy_addr");

            return http_proxy_addr;
        }
        g_strfreev(token);
    }

    LOG_INFO("HTTP proxy address is not set.\n");

    return NULL;
}

void set_emul_hds_attached(bool attached)
{
    _emul_state.hds_attached = attached;
}

bool get_emul_hds_attached(void)
{
    return _emul_state.hds_attached;
}

void set_emul_hds_path(const char *path)
{
    if (path == NULL) {
        memset(_emul_state.hds_path, 0, sizeof(_emul_state.hds_path));
    } else {
        strncpy(_emul_state.hds_path, path, sizeof(_emul_state.hds_path));
        _emul_state.hds_path[sizeof(_emul_state.hds_path) -1] = 0;
    }
}

char* get_emul_hds_path(void)
{
    return _emul_state.hds_path;
}

void set_emul_hds_guest_path(const char *path)
{
    if (path == NULL) {
        memset(_emul_state.hds_guest_path, 0, sizeof(_emul_state.hds_guest_path));
    } else {
        strncpy(_emul_state.hds_guest_path, path, sizeof(_emul_state.hds_guest_path));
        _emul_state.hds_guest_path[sizeof(_emul_state.hds_guest_path) -1] = 0;
    }
}

char* get_emul_hds_guest_path(void)
{
    return _emul_state.hds_guest_path;
}

void set_emul_profile(const char *profile)
{
    LOG_INFO("EMULATOR_PROFILE: %s\n", profile);
    strncpy(_emul_state.emulator_profile, profile, sizeof(_emul_state.emulator_profile));
    _emul_state.emulator_profile[sizeof(_emul_state.emulator_profile) -1] = 0;
}

char* get_emul_profile(void)
{
    return _emul_state.emulator_profile;
}

void set_emuld_connection(bool connected)
{
    _emul_state.emuld_connection = connected;
}

bool get_emuld_connection(void)
{
    return _emul_state.emuld_connection;
}

void set_sdb_connection(bool connected)
{
    _emul_state.sdb_connection = connected;
}

bool get_sdb_connection(void)
{
    return _emul_state.sdb_connection;
}

/* emualtor skin path */
const char* get_emul_skin_path(void)
{
    if (!_emul_info.skin_path) {
        _emul_info.skin_path = get_variable("skin_path");
    }

    return _emul_info.skin_path;
}

/* GPU virtualization */
void set_emul_gpu_accel(bool enable)
{
    _emul_info.gpu_accel_enable = enable;
}

bool get_emul_gpu_accel(void)
{
    return _emul_info.gpu_accel_enable;
}

/* CPU virtualization */
bool get_emul_cpu_accel(void)
{
#ifdef CONFIG_LINUX
    return kvm_allowed;
#else
    return hax_allowed;
#endif

    return false;
}

/* VM ram size */
void set_emul_ram_size(const char *size)
{
    _emul_info.vm_ram_size = size;
}

const char* get_emul_ram_size(void)
{
    return _emul_info.vm_ram_size;
}

/* file sharing path */
void set_emul_file_sharing_path(const char *path)
{
    _emul_info.file_sharing_path = path;
}

const char* get_emul_file_sharing_path(void)
{
    return _emul_info.file_sharing_path;
}

/* VM data path */
void set_emul_vm_data_path(const char *path)
{
    _emul_info.vm_data_path = path;
}

const char* get_emul_vm_data_path(void)
{
    return _emul_info.vm_data_path;
}
