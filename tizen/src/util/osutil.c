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

#include "qemu/osdep.h"
#include "qemu-common.h"

#ifndef CONFIG_WIN32

#include "qemu/error-report.h"

#include "osutil.h"
#include "emulator.h"
#include "emul_state.h"
#include "new_debug_ch.h"
DECLARE_DEBUG_CHANNEL(osutil)


static int lock_file = -1;
static gchar *lock_filename = NULL;
static struct flock _lock = {
    .l_type = F_WRLCK,
    .l_start = 0,
    .l_whence = SEEK_SET,
    .l_len = 0,
};

static sdcard_info info = {
    .fd = -1,
    .lock_file = NULL,
};

static int fd_lock(int fd)
{
    return fcntl(fd, F_SETLK, &_lock);
}

static int fd_unlock(int fd)
{
    struct flock lock = {
        .l_type = F_UNLCK,
        .l_start = _lock.l_start,
        .l_whence = _lock.l_whence,
        .l_len = _lock.l_len,
    };
    return fcntl(fd, F_SETLK, &lock);
}

/*
 * Check the file lock.
 * Emulator locks the whole file exclusively. If one of the current lock's
 * l_type, l_start, l_whence, and l_len is different from my own, other
 * but emulator locks the file and then we will try to lock the file.
 */
static bool fd_checklock(int fd)
{
    struct flock lock = _lock;

    if (fcntl(fd, F_GETLK, &lock) < 0) {
        LOG_INFO("Failed to get lock information: %s\n", strerror(errno));
    } else if (lock.l_type == _lock.l_type &&
               lock.l_start == _lock.l_start &&
               lock.l_whence == _lock.l_whence &&
               lock.l_len == _lock.l_len) {
        return true;
    } else {
        LOG_INFO("Lock: type=%d(%d), start=%d, whence=%d, len=%d, pid=%d\n",
                 lock.l_type, _lock.l_type, (int)lock.l_start, lock.l_whence,
                 (int)lock.l_len, lock.l_pid);
    }
    return false;
}

static void remove_vm_lock_posix(void)
{
    int error = 0;
    if (lock_file == -1) {
        return;
    }

    if (fd_unlock(lock_file)) {
        LOG_INFO("Failed to remove lock from lock file");
    }
    close(lock_file);

    if (lock_filename != NULL) {
        if (unlink(lock_filename) == -1) {
            error = errno;
            LOG_WARNING("Failed to unlink lock file(%d): %s\n",
                    error, strerror(error));
        }
        g_free(lock_filename);
        lock_filename = NULL;
    }

    lock_file = -1;
}

static void notify_remove_lock(Notifier *notifier, void *data)
{
    remove_vm_lock_posix();
}

static Notifier remove_lock = { .notify = notify_remove_lock };

void make_vm_lock_posix(gchar *vms_path)
{
    int error = 0;
    lock_filename = g_strdup_printf("%s/%s", vms_path, VMLOCK_FILE);

    g_assert(lock_filename != NULL);

retry:
    lock_file = open(lock_filename, O_RDWR|O_CREAT, 0666);
    if (lock_file == -1) {
        error = errno;
        LOG_WARNING("Failed to open file for lock(%d): %s\n",
                error, strerror(error));
        error_report("Can not execute this VM. "
                     "The same VM may be running now.");
        exit(1);
    }

    if (fd_lock(lock_file) == -1) {
        error = errno;
        if (error == EAGAIN || error == EACCES) {
            /* Check whether other except emulator locks the file */
            if (fd_checklock(lock_file) == false) {
                close(lock_file);
                LOG_INFO("Try to lock again after sleep\n");
                g_usleep(10000);        /* 10 msec */
                goto retry;
            }
            error_report("Can not execute this VM. "
                         "The same VM may be running now.");
            exit(1);
        }

        LOG_WARNING("Failed to lock image file: %s\n", strerror(error));
        close(lock_file);
        lock_file = -1;
        return;
    }

    emulator_add_exit_notifier(&remove_lock);
}

bool make_sdcard_lock_posix(char *sdcard)
{
    int fd;

    if (info.fd != -1) {
        g_assert(info.lock_file != NULL);
        LOG_INFO("sdcard(%s) is already attached\n", info.lock_file);
        return false;
    }

    fd = qemu_open(sdcard, O_WRONLY);
    if (fd == -1) {
        LOG_WARNING("Failed to open sdcard file: %s\n", strerror(errno));
        return false;
    }

    if (fd_lock(fd) == -1) {
        LOG_WARNING("Failed to lock sdcard file: %s\n", strerror(errno));
        qemu_close(fd);
        return false;
    }

    info.fd = fd;
    info.lock_file = g_strdup(sdcard);
    LOG_INFO("Locked sdcard\n");
    return true;
}

int remove_sdcard_lock_posix(char *sdcard)
{
    /* check whether the sdcard is attached or not */
    if (info.fd == -1) {
        LOG_INFO("No attached sdcard\n");
        return ERR_NODEV;
    }

    if (strcmp(sdcard, info.lock_file) != 0) {
        LOG_INFO("%s is already attached\n", info.lock_file);
        return ERR_NOENT;
    }

    /*
     * Even though we failed to unlock the file, fall through and close fd.
     * Closing fd makes the any lock on the file released.
     */
    if (fd_unlock(info.fd) == -1) {
        LOG_INFO("Failed to unlock sdcard file, %d: %s\n",
                    info.fd, strerror(errno));
    }

    LOG_INFO("Unlocked sdcard\n");
    qemu_close(info.fd);
    info.fd = -1;
    g_free(info.lock_file);
    info.lock_file = NULL;
    return ERR_SUCCESS;
}
#endif
