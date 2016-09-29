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

/**
  @file     osutil.c
  @brief    Common functions for osutil
 */

#include "osutil.h"
#include "debug_ch.h"

#include <curl/curl.h>
#include <string.h>

MULTI_DEBUG_CHANNEL(emulator, osutil);

#ifndef CONFIG_WIN32

#include "emulator.h"
#include "emul_state.h"
#include "maru_err_table.h"

static int lock_file = -1;
static gchar *lock_filename = NULL;
static struct flock _lock = {
    .l_type = F_WRLCK,
    .l_start = 0,
    .l_whence = SEEK_SET,
    .l_len = 0,
};

static sdcard_info info;
#endif
const char *pac_tempfile = ".autoproxy";
size_t write_data(void *ptr, size_t size, size_t nmemb, FILE *stream)
{
    size_t written;
    written = fwrite(ptr, size, nmemb, stream);
    return written;
}

void download_url(char *url)
{
    CURL *curl;
    FILE *fp;
    CURLcode res;

    curl = curl_easy_init();
    if (curl) {
        fp = fopen(pac_tempfile, "wb");
        if(fp == NULL) {
            ERR("failed to fopen(): %s\n", pac_tempfile);
            return;
        }
        curl_easy_setopt(curl, CURLOPT_URL, url);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_data);
        /* just in case network does not work */
        curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, 3000);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);

        res = curl_easy_perform(curl);
        if (res != 0) {
            ERR("Fail to download pac file: %s\n", url);
        }

        curl_easy_cleanup(curl);
        fclose(fp);
    }

    return;
}

void remove_string(char *src, char *dst, const char *toremove)
{
    int len = strlen(toremove);
    int i, j;
    int max_len = strlen(src);

    for(i = len, j = 0; i < max_len; i++)
    {
        dst[j++] = src[i];
    }

    dst[j] = '\0';
}

#ifndef CONFIG_WIN32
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
        INFO("Failed to get lock information: %s\n", strerror(errno));
    } else if (lock.l_type == _lock.l_type &&
               lock.l_start == _lock.l_start &&
               lock.l_whence == _lock.l_whence &&
               lock.l_len == _lock.l_len) {
        return true;
    } else {
        INFO("Lock: type=%d(%d), start=%d, whence=%d, len=%d, pid=%d\n",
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
        INFO("Failed to remove lock from lock file");
    }
    close(lock_file);

    if (lock_filename != NULL) {
        if (unlink(lock_filename) == -1) {
            error = errno;
            ERR("Failed to unlink lock file(%d): %s\n",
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
        ERR("Failed to create file for lock(%d): %s\n",
           error, strerror(error));
        maru_register_exit_msg(MARU_EXIT_UNKNOWN,
                    "Cannot execute this VM.\n"
                    "Failed to create file for lock.");
        exit(1);

    }

    if (fd_lock(lock_file) == -1) {
        error = errno;
        if (error == EAGAIN || error == EACCES) {
            /* Check whether other except emulator locks the file */
            if (fd_checklock(lock_file) == false) {
                close(lock_file);
                INFO("Try to lock again after sleep\n");
                g_usleep(10000);        /* 10 msec */
                goto retry;
            }
            maru_register_exit_msg(MARU_EXIT_UNKNOWN,
                        "Cannot execute this VM.\n"
                        "The same VM may be running now.");
            exit(1);
        }

        ERR("Failed to lock image file: %s\n", strerror(error));
        close(lock_file);
        lock_file = -1;
        return;
    }

    emulator_add_exit_notifier(&remove_lock);
}

inline bool make_sdcard_lock_posix(char *sdcard)
{
    char *lock_file = g_strdup_printf("%s.lck", sdcard);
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
    INFO("Get file lock: %s\n", lock_file);
    return true;
}

inline int remove_sdcard_lock_posix(char *sdcard)
{
    errno = 0;
    char *lock_file = g_strdup_printf("%s.lck", sdcard);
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

    INFO("unlock success: %s\n", lock_file);
    close(fd);
    close(info.fd);
    return ERR_SUCCESS;
}
#endif
