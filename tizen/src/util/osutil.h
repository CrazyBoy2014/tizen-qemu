/*
 * Emulator
 *
 * Copyright (C) 2011, 2012 Samsung Electronics Co., Ltd. All rights reserved.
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

#ifndef __OSUTIL_H__
#define __OSUTIL_H__

#include "qemu-common.h"
#include "emulator_common.h"

#define HTTP_PROTOCOL "http="
#define HTTP_PREFIX "http://"
#define HTTPS_PROTOCOL "https="
#define FTP_PROTOCOL "ftp="
#define SOCKS_PROTOCOL "socks="
#define DIRECT "DIRECT"
#define PROXY "PROXY"
#define MAXPORTLEN 6
#define DEFAULTBUFLEN 512

#define GNOME_PROXY_MODE 0
#define GNOME_PROXY_AUTOCONFIG_URL 1
#define GNOME_PROXY_HTTP_HOST 2
#define GNOME_PROXY_HTTP_PORT 3
#define GNOME_PROXY_HTTPS_HOST 4
#define GNOME_PROXY_HTTPS_PORT 5
#define GNOME_PROXY_FTP_HOST 6
#define GNOME_PROXY_FTP_PORT 7
#define GNOME_PROXY_SOCKS_HOST 8
#define GNOME_PROXY_SOCKS_PORT 9
#define GCONFTOOL 0
#define GSETTINGS 1

#define ERR_SUCCESS 0
#define ERR_UNLCK 4
#define ERR_LCK   5
#define ERR_NOENT 6

extern const char *pac_tempfile;

void check_vm_lock_os(void);
void make_vm_lock_os(void);
void remove_vm_lock_os(void);
bool make_sdcard_lock_os(char *sdcard);
int remove_sdcard_lock_os(char *sdcard);

void set_bin_path_os(char const *const);
typedef struct sdcard_info
{
#ifndef CONFIG_WIN32
    int fd;
#else
    HANDLE handle;
#endif
    char* lock_file; /* reserved for future use */
} sdcard_info;
extern sdcard_info info;

#ifndef CONFIG_WIN32
bool make_sdcard_lock_posix(char *sdcard);
int remove_sdcard_lock_posix(char *sdcard);
#endif

void print_system_info_os(void);

void get_host_proxy_os(char *, char *, char *, char *);

void download_url(char *);
size_t write_data(void *, size_t, size_t, FILE *);
void remove_string(char *, char *, const char *);

#if defined(CONFIG_SPICE) && defined(CONFIG_LINUX)
void get_process_id(char const *process_name, char *first_param, int *pid, int *pscount);
void execute_websocket(int port);
void execute_nodejs(void);
void clean_websocket_port(int signal);
void nodejs_init(void);
void websocket_init(void);
void spice_pkg_install(void);
//int get_pkg_install_cnt(char const *pkg);
//bool install_pkg(char const *pkg, char *installed_pkg);
//void* run_daemon_thread(void *args);
//void* run_daemon_thread2(void *args);
//bool send_cmd(char const *cmd);
#endif

static inline int get_timeofday(char *buf, size_t size)
{
    qemu_timeval tv;
    time_t ti;
    struct tm *ptm = NULL;
    int ret;

    qemu_gettimeofday(&tv);
    ti = tv.tv_sec;

    /* In this case, localtime_r() function is not necessary. */
    ptm = localtime(&ti);
    ret = strftime(buf, size, "%H:%M:%S", ptm);

    return ret + g_snprintf(buf + ret, size - ret, ".%06ld", (long)tv.tv_usec);
}

int get_number_of_processors(void);

#endif // __OS_UTIL_H__

