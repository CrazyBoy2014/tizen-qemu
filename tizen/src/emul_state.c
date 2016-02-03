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
#include <fcntl.h>
extern bool hax_allowed;
#endif

#include "ui/console.h"
#include "sysemu/sysemu.h"
#include "block/block_int.h"
#include "sysemu/block-backend.h"
#include "net/net.h"
#include "qmp-commands.h"
#include "fsdev/qemu-fsdev.h"

#include "emulator.h"
#include "emulator_options.h"
#include "hw/virtio/maru_virtio_touchscreen.h"
#include "hw/virtio/maru_virtio_evdi.h"
#include "util/new_debug_ch.h"

#ifdef CONFIG_JAVA_UI
#include "skin/maruskin_server.h"
#endif

DECLARE_DEBUG_CHANNEL(emul_state);

#define MAXLEN  512
#define HTTP_PROXY_PREFIX "http_proxy="
#define HOST_IP_PREFIX "host_ip="

static EmulatorConfigInfo _emul_info = {0,};
static EmulatorConfigState _emul_state;

/* misc */
#ifdef SUPPORT_LEGACY_ARGS
// for compatibility
char log_path[PATH_MAX] = { 0, };
#endif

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
        for (i = len, j = 0; i < max_len; i++) {
            if (buf[i] == ' ' || buf[i] == '\0') {
                break;
            }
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

int get_max_touch_point(void)
{
    if (ts) {
        return ts->max_finger;
    } else {
        return 1;
    }
}

/* base port for emualtor vm */
void set_emul_vm_base_port(int port)
{
    _emul_info.vm_base_port = port;
    if (is_netclient_tap_attached()) {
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
#ifdef CONFIG_JAVA_UI
        notify_emul_reset();
#endif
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

//
// cleaned-up
//

// launch_conf_path
// only set by emulator.c when start up
const char *launch_conf_file = NULL;

// bin path
// only set by osutil-{OS}.c when start up
const char *bin_path = NULL;

const char *get_bin_path(void)
{
    if (bin_path) {
        return bin_path;
    }

    return "";
}

// emulator kernel log file
static const char *kernel_log_redirect_file = NULL;

const char *get_kernel_log_redirect_file(void)
{
    // TODO: kernel log path should be aquired from char device.
    if (kernel_log_redirect_file) {
        return kernel_log_redirect_file;
    }

    const char *vms_path = get_variable("vms_path");
    const char *vm_name = get_variable("vm_name");
    if (!vms_path || !vm_name) {
        // we can not specify log path.
        // emulator may not be launched from emulator-manager.
        kernel_log_redirect_file = g_strdup("");
    }
    else {
        kernel_log_redirect_file =
            g_strdup_printf("%s/%s/logs/emulator.klog", vms_path, vm_name);
    }

    return kernel_log_redirect_file;
}

// emulator log file
static const char *log_redirect_file = NULL;

#ifdef CONFIG_WIN32
// for checking Windows version
extern OSVERSIONINFO osvi;
#endif

const char *get_log_redirect_file(void)
{
#ifdef SUPPORT_LEGACY_ARGS
    if (log_path[0]) {
        return log_path;
    }
#endif
    int result = -1;
    char log_filename[PATH_MAX];

    // should we compare stdout(fd/1) and stderr(fd/2) ??
#if defined(CONFIG_LINUX)
    result = readlink("/proc/self/fd/1", log_filename, PATH_MAX);
    if (result >= 0) {
        log_filename[result] = '\0';
    }
#elif defined(CONFIG_DARWIN)
    result = fcntl(STDOUT_FILENO, F_GETPATH, log_filename);
#elif defined(CONFIG_WIN32)
# if WINVER >= 0x600
    // works only vista or newer...
    if (osvi.dwMajorVersion >= 6) {
        char win32_log_filename_normalized[PATH_MAX];
        HANDLE handle_stdout = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD ret = GetFinalPathNameByHandle(handle_stdout,
                win32_log_filename_normalized,
                PATH_MAX, FILE_NAME_NORMALIZED);
        // strip "\\?\"
        if (ret > 0) {
            g_stpcpy(log_filename, win32_log_filename_normalized + 4);
            result = 0;
        } else {
            result = -1;
        }
    }
# endif
#endif
    if (log_redirect_file) {
        g_free((void *)log_redirect_file);
    }

    if (result >= 0) {
        log_redirect_file = g_strdup(log_filename);
    } else {
    // fail safe
        LOG_WARNING("Can not identify log redirection path, "
                "We should assume it !!!\n");

        const char *vms_path = get_variable("vms_path");
        const char *vm_name = get_variable("vm_name");
        if (!vms_path || !vm_name) {
            // we can not specify log path.
            // emulator may not be launched from emulator-manager.
            log_redirect_file = g_strdup("");
        }
        else {
            log_redirect_file =
                g_strdup_printf("%s/%s/logs/emulator.log", vms_path, vm_name);
        }
    }

    return log_redirect_file;
}

// drive image file
static const char *drive_image_file = NULL;

const char *get_drive_image_file(void)
{
    if (drive_image_file) {
        return drive_image_file;
    }

    // we should parse from "drive" parameter.
    // so qemu_main() had to be called before.
    BlockBackend *bb = blk_by_name("drive");
    if (bb) {
        BlockDriverState *bs = blk_bs(bb);
        drive_image_file = g_strdup(bs->filename);

        return drive_image_file;
    }

    // called before device initialized
    // or very weired situation
    LOG_WARNING("Can not identify main drive image file !!!\n");

    return "";
}

const char *get_drive_image_ver(void)
{
    return get_variable("image_ver");
}

// swap image file
static const char *swap_image_file = NULL;

const char *get_swap_image_file(void)
{
    if (swap_image_file) {
        return swap_image_file;
    }

    // we should parse from "swap" parameter.
    // so qemu_main() had to be called before.
    BlockBackend *bb = blk_by_name("swap");
    if (bb) {
        BlockDriverState *bs = blk_bs(bb);
        swap_image_file = g_strdup(bs->filename);

        return swap_image_file;
    }

    // called before device initialized
    // or very weired situation
    LOG_WARNING("Can not identify swap image file !!!\n");

    return "";
}

// kernel file
const char *get_kernel_file(void)
{
    return qemu_opt_get(qemu_get_machine_opts(), "kernel");
}

// http proxy
static const char *http_proxy_addr = NULL;

const char *get_http_proxy_addr(void)
{
    if (http_proxy_addr) {
        return http_proxy_addr;
    }

    const char *kernel_cmdline = qemu_opt_get(qemu_get_machine_opts(), "append");

    // kernel cmdline always contains proxy information
    char *buf = g_strstr_len(kernel_cmdline, -1, HTTP_PROXY_PREFIX);
    if (buf) {
        char **token = g_strsplit_set(buf, "= ", 3);
        if (token[0] && token[1] && g_strcmp0(token[1], "")) {
            http_proxy_addr = g_strdup(token[1]);
            g_strfreev(token);

            LOG_INFO("HTTP proxy address: %s\n", http_proxy_addr);

            return http_proxy_addr;
        }
        g_strfreev(token);
    }

    http_proxy_addr = g_strdup("");

    LOG_INFO("HTTP proxy address is not set.\n");

    return http_proxy_addr;
}

// vm_name
static const char *vm_name = NULL;

const char *get_vm_name(void)
{
    if (vm_name) {
        return vm_name;
    }

    // check variable
    const char *var_vm_name = get_variable("vm_name");

    // check drive image name
    char *drive_file_vm_name = g_path_get_basename(get_drive_image_file());

    // remove file extension
    char *last_dot = g_strrstr(drive_file_vm_name, ".");
    if (last_dot) {
        *last_dot = '\0';
    }

    // if it has "emulimg-" prefix - it may be made by emulator-manager
    // we should remove it
    int start_index = 0;
    if (!strncmp("emulimg-", drive_file_vm_name, 8)) {
        start_index = 8;
    }

    if (g_strcmp0(var_vm_name, drive_file_vm_name + start_index)) {
        // when drive_file_vm_name != var_vm_name
        // we should warn to users
        LOG_WARNING("vm_name and image_file_name is not matched\n");
    } else {
        // we choose drive_file_vm_name when var_vm_name is not provided
        // or they contain same name
    }

    vm_name = g_strdup(drive_file_vm_name + start_index);

    g_free(drive_file_vm_name);

    LOG_INFO("VM name: %s\n", vm_name);

    return vm_name;
}

const char *get_profile_name(void)
{
    return vio_evdi->profile;
}

// host directory sharing path
const char* get_host_directory_sharing_path(void)
{
    FsDriverEntry *sharing_entry = get_fsdev_fsentry((char*)DEFAULT_STATIC_HDS_ID);
    const char *sharing_path = (sharing_entry != NULL ? sharing_entry->path : NULL);

    return sharing_path;
}

// GPU virtualization
static bool gpu_accel_enabled;

bool is_gpu_accel_enabled(void)
{
    static bool is_done;
    PciInfoList *info_list, *info;
    Error *err = NULL;

    if (is_done) {
        return gpu_accel_enabled;
    }

    info_list = qmp_query_pci(&err);
    if (err) {
        LOG_WARNING("PCI devices not supported\n");
        error_free(err);
        is_done = true;
        return false;
    }

    for (info = info_list; info; info = info->next) {
        PciDeviceInfoList *dev;

        for (dev = info->value->devices; dev; dev = dev->next) {
            /* TODO: use defines in the pci_regs.h
                     instead of the hard coding */
            if (dev->value->id.vendor == 0x19B1
                && dev->value->id.device == 0x1010) {
                gpu_accel_enabled = true;
            }
        }
    }

    qapi_free_PciInfoList(info_list);
    is_done = true;

    return gpu_accel_enabled;
}

// ram size
uint64_t get_ram_size(void)
{
    return ram_size;
}

// look-up PCI devices
bool is_pci_device_enabled(int device_id)
{
    bool is_enabled = false;
    PciInfoList *info_list, *info;
    Error *err = NULL;

    info_list = qmp_query_pci(&err);
    if (err) {
        LOG_WARNING("PCI devices not supported\n");
        error_free(err);
        return false;
    }

    for (info = info_list; info; info = info->next) {
        PciDeviceInfoList *dev;
        for (dev = info->value->devices; dev; dev = dev->next) {
            if (dev->value->id.device == device_id) {
                is_enabled = true;
                break;
            }
        }
    }

    qapi_free_PciInfoList(info_list);

    return is_enabled;
}

// mouse input
bool is_mouse_enabled(void)
{
    /* TODO: If the maru mouse device is added,
     * the device id should to be changed for it.
    */
    return !is_pci_device_enabled(PCI_DEVICE_ID_VIRTIO_TOUCHSCREEN);
}

// touchscreen input
bool is_touchscreen_enabled(void)
{
    return is_pci_device_enabled(PCI_DEVICE_ID_VIRTIO_TOUCHSCREEN);
}

// tap attached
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

// vm_data_path
static const char *vm_data_path = NULL;

#ifdef SUPPORT_LEGACY_ARGS
void set_vm_data_path(const char *path)
{
    vm_data_path = path;

    LOG_INFO("VM data path: %s\n", vm_data_path);
}
#endif

const char *get_vm_data_path(void)
{
    if (vm_data_path) {
        return vm_data_path;
    }

    // check drive image file path
    char *drive_image_path = g_path_get_dirname(get_drive_image_file());

    // check launch conf file path
    char *conf_file_path = g_path_get_dirname(launch_conf_file);

    if (g_strcmp0(drive_image_path, conf_file_path)) {
        // when drive_image_path != launch_conf_path
        // we should warn to users
        LOG_WARNING("drive_image_path and launch_conf_path is not matched\n");
    }

    vm_data_path = drive_image_path;

    g_free(conf_file_path);

    LOG_INFO("VM data path: %s\n", vm_data_path);

    return vm_data_path;
}

const char *get_sdcard_image_path(void)
{
    const char *vm_data_path = get_vm_data_path();
#ifndef CONFIG_WIN32
    const gchar* sdcard_rel_path = g_strdup_printf("%s/../../sdcard/", vm_data_path);
#else
    const gchar* sdcard_rel_path = g_strdup_printf("%s\\..\\..\\sdcard\\", vm_data_path);
#endif
    char sdcard_abs_path[PATH_MAX + 1];

    char *ptr = realpath(sdcard_rel_path, sdcard_abs_path);
    if (!ptr) {
        LOG_WARNING("fail to get absolute path!\n");
        return sdcard_rel_path;
    }
#ifndef CONFIG_WIN32
    const char *sdcard_path = g_strdup_printf("%s/", sdcard_abs_path);
#else
    const char *sdcard_path;
    int path_length = strnlen(sdcard_abs_path, sizeof(sdcard_abs_path));

    if (sdcard_abs_path[path_length - 1] != '\\') {
        sdcard_path = g_strdup_printf("%s\\", sdcard_abs_path);
    } else {
        sdcard_path = g_strdup(sdcard_abs_path);
    }
#endif
    g_free((void*)sdcard_rel_path);

    LOG_INFO("SD card path: %s\n", sdcard_path);
    return sdcard_path;
}

// display resolution
// only set by vl.c when start up
int initial_resolution_width = -1;
int initial_resolution_height = -1;

#ifdef CONFIG_JAVA_UI
static void set_resolution_legacy(void)
{
    const char *resolution = get_variable("display_resolution");
    if (!resolution) {
        error_report("variable [display_resolution] is required.");
        exit(1);
    }
    char **splitted = g_strsplit(resolution, "x", 2);
    if (!splitted[0] || !splitted[1]) {
        error_report("resolution value [%s] is weird. Please use format \"WIDTHxHEIGHT\"", resolution);
        g_strfreev(splitted);
        exit(1);
    }
    else {
        set_initial_display_resolution(g_ascii_strtoull(splitted[0], NULL, 0),
                g_ascii_strtoull(splitted[1], NULL, 0));
    }
    g_strfreev(splitted);
}
#endif

void set_initial_display_resolution(int width, int height)
{
    LOG_INFO("initial display resolution: %dx%d\n", width, height);

    initial_resolution_width = width;
    initial_resolution_height = height;
}

int get_display_resolution_width(void)
{
#ifndef CONFIG_JAVA_UI
    return qemu_console_get_width(NULL, initial_resolution_width);
#else
    if (display_type == DT_MARU_QT_ONSCREEN ||
            display_type == DT_MARU_QT_OFFSCREEN) {
        return qemu_console_get_width(NULL, initial_resolution_width);
    }
    if (initial_resolution_width == -1) {
        set_resolution_legacy();
    }
    // for JAVA_UI
    return initial_resolution_width;
#endif
}

int get_display_resolution_height(void)
{
#ifndef CONFIG_JAVA_UI
    return qemu_console_get_height(NULL, initial_resolution_height);
#else
    if (display_type == DT_MARU_QT_ONSCREEN ||
            display_type == DT_MARU_QT_OFFSCREEN) {
        return qemu_console_get_height(NULL, initial_resolution_height);
    }
    if (initial_resolution_height == -1) {
        set_resolution_legacy();
    }
    // for JAVA_UI
    return initial_resolution_height;
#endif
}

#ifdef CONFIG_JAVA_UI
/* skin enabled */
static bool skin_enabled = true;

void set_skin_enabled(bool enabled)
{
    skin_enabled = enabled;
}

bool is_skin_enabled(void)
{
    return skin_enabled;
}
#endif

static void emul_state_notify_exit(Notifier *notifier, void *data)
{
    g_free((void *)launch_conf_file);
    launch_conf_file = NULL;

    g_free((void *)bin_path);
    bin_path = NULL;

    g_free((void *)kernel_log_redirect_file);
    kernel_log_redirect_file = NULL;

    g_free((void *)log_redirect_file);
    log_redirect_file = NULL;

    g_free((void *)drive_image_file);
    drive_image_file = NULL;

    g_free((void *)swap_image_file);
    swap_image_file = NULL;

    g_free((void *)http_proxy_addr);
    http_proxy_addr = NULL;

    g_free((void *)vm_name);
    vm_name = NULL;

    g_free((void *)vm_data_path);
    vm_data_path = NULL;
}

static Notifier emul_state_exit = { .notify = emul_state_notify_exit };

void init_emul_state(void)
{
    emulator_add_exit_notifier(&emul_state_exit);
}
