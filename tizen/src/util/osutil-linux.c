/*
 * osutil
 *
 * Copyright (C) 2012 - 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * SeokYeon Hwang <syeon.hwang@samsung.com>
 * MunKyu Im <munkyu.im@samsung.com>
 * Sangho Park <sangho.p@samsung.com>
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

/**
  @file     osutil-linux.c
  @brief    Collection of utilities for linux
 */

#include <linux/version.h>
#include <sys/utsname.h>
#include <sys/sysinfo.h>
#include <errno.h>

#include "png.h"

#include "osutil.h"
#include "emul_state.h"
#include "qemu/osdep.h"

#ifndef CONFIG_LINUX
#error
#endif

#include "new_debug_ch.h"
DECLARE_DEBUG_CHANNEL(osutil);

void make_vm_lock_os(gchar *vms_path) {
    make_vm_lock_posix(vms_path);
}

void set_bin_path_os(char const *const exec_argv)
{
    char link_path[PATH_MAX] = { 0, };
    char bin_path_os[PATH_MAX] = { 0, };
    char *file_name = NULL;

    ssize_t len = readlink("/proc/self/exe", link_path, sizeof(link_path) - 1);

    if (len < 0 || len > (sizeof(link_path) - 1)) {
        perror("set_bin_path error : ");
        return;
    }

    link_path[len] = '\0';

    file_name = g_strrstr(link_path, "/");
    g_strlcpy(bin_path_os, link_path, strlen(link_path) - strlen(file_name) + 1);

    g_strlcat(bin_path_os, "/", PATH_MAX);

    bin_path = g_strdup(bin_path_os);
}

int get_number_of_processors(void)
{
    int num_processors = 0;

    num_processors = sysconf(_SC_NPROCESSORS_ONLN);
    if (num_processors < 1) {
        num_processors = 1;
    }
    LOG_INFO("Number of processors : %d\n", num_processors);

    return num_processors;
}

static void _system(const char *buf)
{
    if (system(buf) < 0) {
        LOG_INFO("system function command '%s' \
                returns error !", buf);
    }
}

static void get_lsb(void)
{
    int fd;

    /*
     * lsb_release(1) is defined at LSB spec
     * while the spec does not define /etc/lsb-release.
     * At first, try to read from /etc/lsb-release in order to avoid system(3).
     * If open(2) to the file is failed, try to system(lsb_release).
     */
    LOG_INFO("* Linux distribution infomation :\n");
    fd = qemu_open("/etc/lsb-release", O_RDONLY, NULL);
    if (fd >= 0) {
        char buf[4096];
        int ret;
        do {
            ret = read(fd, buf, sizeof(buf));
            if (ret > 0) {
                LOG_INFO("%.*s\n", ret, buf);
            }
        } while (ret == sizeof(buf));
        if (ret < 0) {
            LOG_INFO("Failed to read file for lsb: %s\n", strerror(errno));
        }
        qemu_close(fd);
    } else {
        _system("lsb_release -d -r -c");
    }
}

void print_system_info_os(void)
{
    LOG_INFO("* Linux\n");
    LOG_INFO("* LibPNG Version : %s\n", PNG_LIBPNG_VER_STRING);

    /* depends on building */
    LOG_INFO("* QEMU build machine linux kernel version : %d.%d.%d\n",
        LINUX_VERSION_CODE >> 16,
        (LINUX_VERSION_CODE >> 8) & 0xff,
        LINUX_VERSION_CODE & 0xff);

    /* depends on launching */
    struct utsname host_uname_buf;
    if (uname(&host_uname_buf) == 0) {
        LOG_INFO("* Host machine uname : %s %s %s %s %s\n",
            host_uname_buf.sysname, host_uname_buf.nodename,
            host_uname_buf.release, host_uname_buf.version,
            host_uname_buf.machine);
    }

    /* get linux distribution information */
    get_lsb();

    get_number_of_processors();

    struct sysinfo sys_info;
    if (sysinfo(&sys_info) == 0) {
        LOG_INFO("* Total Ram : %llu kB, Free: %llu kB\n",
            sys_info.totalram * (unsigned long long)sys_info.mem_unit / 1024,
            sys_info.freeram * (unsigned long long)sys_info.mem_unit / 1024);
    }

    /* pci device description */
    LOG_INFO("* Host PCI devices :\n");
    _system("lspci");
}

bool make_sdcard_lock_os(char *sdcard)
{
    return make_sdcard_lock_posix(sdcard);
}


int remove_sdcard_lock_os(char *sdcard)
{
    return remove_sdcard_lock_posix(sdcard);
}
