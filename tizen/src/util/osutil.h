/*
 * osutil
 *
 * Copyright (C) 2012-2016 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * SeokYeon Hwang <syeon.hwang@samsung.com>
 * MunKyu Im <munkyu.im@samsung.com>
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

#include "qemu/osdep.h"
#include "emulator_common.h"

#include "sysemu/sysemu.h"
#ifdef CONFIG_WIN32
#include "sysemu/os-win32.h"
#else
#include "sysemu/os-posix.h"
#endif

#define ERR_SUCCESS 0
#define ERR_NODEV   4   /* ACT_SDCARD_DETACH_FAIL. No sdcard attached. */
#define ERR_BUSY    5   /* ACT_SDCARD_ATTACH_FAIL. Already sdcard attached. */
#define ERR_NOENT   6   /* ACT_SDCARD_NO_ATTACH_FOUND. Other sdcard attached. */
#define VMLOCK_FILE "vm.lock"

extern const char *pac_tempfile;

void make_vm_lock_os(gchar *vms_path);
bool make_sdcard_lock_os(char *sdcard);
int remove_sdcard_lock_os(char *sdcard);

#ifndef CONFIG_WIN32
void make_vm_lock_posix(gchar *dirname);

bool make_sdcard_lock_posix(char *sdcard);
int remove_sdcard_lock_posix(char *sdcard);
#else
void get_java_path_win32(const char **java_path);
bool check_integrity_level_and_respawn(void);
#endif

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

void print_system_info_os(void);
int get_number_of_processors(void);

/* define qemu_timeval and qemu_gettimeofday() which dropped from QEMU in 2022 */

#ifndef CONFIG_WIN32
typedef struct timeval qemu_timeval;
#define qemu_gettimeofday(tp) gettimeofday(tp, NULL)
#else
typedef struct {
    long tv_sec;
    long tv_usec;
} qemu_timeval;
static inline int qemu_gettimeofday(qemu_timeval *tp);

/* Offset between 1/1/1601 and 1/1/1970 in 100 nanosec units */
#define _W32_FT_OFFSET (116444736000000000ULL)

static inline int qemu_gettimeofday(qemu_timeval *tp)
{
  union {
    unsigned long long ns100; /*time since 1 Jan 1601 in 100ns units */
    FILETIME ft;
  }  _now;

  if(tp) {
      GetSystemTimeAsFileTime (&_now.ft);
      tp->tv_usec=(long)((_now.ns100 / 10ULL) % 1000000ULL );
      tp->tv_sec= (long)((_now.ns100 - _W32_FT_OFFSET) / 10000000ULL);
  }
  /* Always return 0 as per Open Group Base Specifications Issue 6.
     Do not set errno on error.  */
  return 0;
}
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

    return ret + g_snprintf(buf + ret, size - ret, ".%03ld", (long)tv.tv_usec/1000);
}

static inline void get_java_path(const char **java_path)
{
#ifdef CONFIG_WIN32
    get_java_path_win32(java_path);
#else
    *java_path = "java";
#endif
}

#endif // __OS_UTIL_H__

