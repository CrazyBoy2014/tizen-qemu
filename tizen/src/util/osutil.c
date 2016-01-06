/*
 * osutil
 *
 * Copyright (C) 2012 - 2016 Samsung Electronics Co., Ltd. All rights reserved.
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

/**
  @file     osutil.c
  @brief    Common functions for osutil
 */

#include "qemu-common.h"

#ifndef CONFIG_WIN32

#include "qemu/error-report.h"

#include "osutil.h"
#include "emulator.h"
#include "emul_state.h"

#include "new_debug_ch.h"
DECLARE_DEBUG_CHANNEL(osutil)


static int lock_file = -1;

static sdcard_info info;

static int fd_lock(int fd)
{
    struct flock lock;

    lock.l_type = F_WRLCK;
    lock.l_start = 0;
    lock.l_whence = SEEK_SET;
    lock.l_len = 0;
    lock.l_pid = getpid();

    return fcntl(fd, F_SETLK, &lock);
}

static int fd_unlock(int fd)
{
    struct flock lock;

    lock.l_type = F_UNLCK;
    lock.l_start = 0;
    lock.l_whence = SEEK_SET;
    lock.l_len = 0;
    lock.l_pid = getpid();

    return fcntl(fd, F_SETLK, &lock);
}

static void remove_vm_lock_posix(void)
{
    g_assert(lock_file != -1);

    if (fd_unlock(lock_file)) {
        LOG_WARNING("Failed to remove lock from lock file");
    }
    close(lock_file);

    lock_file = -1;
}

static void notify_remove_lock(Notifier *notifier, void *data)
{
    remove_vm_lock_posix();
}

static Notifier remove_lock = { .notify = notify_remove_lock };

#define RETRY_COUNT 10
void make_vm_lock_posix(void)
{
    const char *image_file = get_drive_image_file();
    int error = 0, i;

    g_assert(lock_file == -1);
    g_assert(image_file != NULL);

    for (i = 0; i < RETRY_COUNT; ++i) {
        lock_file = open(image_file, O_RDWR);
        if (lock_file == -1) {
            error = errno;
            LOG_WARNING("Failed to open image file for lock: %s\n",
                    strerror(error));
            return;
        }

        if (fd_lock(lock_file) == -1) {
            error = errno;
            if (error == EAGAIN || error == EACCES) {
                if (i == RETRY_COUNT - 1) {
                    error_report("Can not execute this VM. "
                            "The same VM may be running now.");
                    exit(1);
                }
                g_usleep(10000);    /* 10 msec */
            }

            LOG_WARNING("Failed to lock image file: %s\n", strerror(error));
            close(lock_file);
            lock_file = -1;
            return;
        }
    }

    emulator_add_exit_notifier(&remove_lock);
}

bool make_sdcard_lock_posix(char *sdcard)
{
    char *lock_file = g_strdup_printf("%s-%d.lck", sdcard, getpid());
    int fd = open(lock_file, O_CREAT|O_RDWR, 0666);
    if (fd == -1)
    {
        perror("file open error : ");
        return false;
    }
    if (fd_lock(fd) == -1)
    {
        perror("file is lock ");
        close(fd);
        return false;
    }
    info.fd = fd;
    LOG_INFO("Get file lock: %s\n", lock_file);
    return true;
}

int remove_sdcard_lock_posix(char *sdcard)
{
    errno = 0;
    char *lock_file = g_strdup_printf("%s-%d.lck", sdcard, getpid());
    int fd = open(lock_file, O_RDWR, 0666);
    if (fd == -1)
    {
        perror("file open error : ");
        if(errno == ENOENT) {
            return ERR_NOENT;
        }
        return ERR_UNLCK;
    }

    if (fd_unlock(fd) == -1)
    {
        perror("file unlock error ");
        close(fd);
        return ERR_UNLCK;
    }

    if (unlink(lock_file) < 0) {
        perror("unlink error ");
        close(fd);
        return ERR_UNLCK;
    }

    LOG_INFO("unlock success: %s\n", lock_file);
    close(fd);
    close(info.fd);
    return ERR_SUCCESS;
}
#endif
