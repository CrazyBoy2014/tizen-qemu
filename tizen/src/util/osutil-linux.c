/*
 * Emulator
 *
 * Copyright (C) 2012 - 2014 Samsung Electronics Co., Ltd. All rights reserved.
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

/**
  @file     osutil-linux.c
  @brief    Collection of utilities for linux
 */

#include <png.h>
#include "osutil.h"
#include "emulator.h"
#include "emul_state.h"
#include "debug_ch.h"
#include "maru_err_table.h"
#include "sdb.h"
#include "emulator_options.h"

#ifndef CONFIG_LINUX
#error
#endif

#include <string.h>
#include <unistd.h>
#include <sys/shm.h>
#include <sys/ipc.h>
#include <linux/version.h>
#include <sys/utsname.h>
#include <sys/sysinfo.h>
#ifdef CONFIG_SPICE
#include <dirent.h>
#endif

MULTI_DEBUG_CHANNEL(emulator, osutil);

static int g_shmid;
static char *g_shared_memory;

extern char tizen_target_img_path[];

void check_vm_lock_os(void)
{
    int shm_id;
    void *shm_addr;
    uint32_t port;
    int val;
    struct shmid_ds shm_info;

    for (port = 26100; port < 26200; port += 10) {
        shm_id = shmget((key_t)port, 0, 0);
        if (shm_id != -1) {
            shm_addr = shmat(shm_id, (void *)0, 0);
            if ((void *)-1 == shm_addr) {
                ERR("error occured at shmat()\n");
                break;
            }

            val = shmctl(shm_id, IPC_STAT, &shm_info);
            if (val != -1) {
                INFO("count of process that use shared memory : %d\n",
                    shm_info.shm_nattch);
                if ((shm_info.shm_nattch > 0) &&
                    g_strcmp0(tizen_target_img_path, (char *)shm_addr) == 0) {
                    if (check_port_bind_listen(port + 1) > 0) {
                        shmdt(shm_addr);
                        continue;
                    }
                    shmdt(shm_addr);
                    maru_register_exit_msg(MARU_EXIT_UNKNOWN,
                                        "Can not execute this VM.\n"
                                        "The same name is running now.");
                    exit(0);
                } else {
                    shmdt(shm_addr);
                }
            }
        }
    }
}

void make_vm_lock_os(void)
{
    int base_port;

    check_vm_lock_os();

    base_port = get_emul_vm_base_port();

    g_shmid = shmget((key_t)base_port, getpagesize(), 0666|IPC_CREAT);
    if (g_shmid == -1) {
        ERR("shmget failed\n");
        perror("osutil-linux: ");
        return;
    }

    g_shared_memory = shmat(g_shmid, (char *)0x00, 0);
    if (g_shared_memory == (void *)-1) {
        ERR("shmat failed\n");
        perror("osutil-linux: ");
        return;
    }

    g_sprintf(g_shared_memory, "%s", tizen_target_img_path);
    INFO("shared memory key: %d value: %s\n",
        base_port, (char *)g_shared_memory);

    if (shmdt(g_shared_memory) == -1) {
        ERR("shmdt failed\n");
        perror("osutil-linux: ");
    }
}

void remove_vm_lock_os(void)
{
    if (shmctl(g_shmid, IPC_RMID, 0) == -1) {
        ERR("shmctl failed\n");
        perror("osutil-linux: ");
    }
}


void set_bin_path_os(char const *const exec_argv)
{
    char link_path[PATH_MAX] = { 0, };
    char bin_path[PATH_MAX] = { 0, };
    char *file_name = NULL;

    ssize_t len = readlink("/proc/self/exe", link_path, sizeof(link_path) - 1);

    if (len < 0 || len > (sizeof(link_path) - 1)) {
        perror("set_bin_path error : ");
        return;
    }

    link_path[len] = '\0';

    file_name = g_strrstr(link_path, "/");
    g_strlcpy(bin_path, link_path, strlen(link_path) - strlen(file_name) + 1);

    g_strlcat(bin_path, "/", PATH_MAX);

    set_variable(KEYWORD_BIN_PATH, bin_path, true);

#ifdef CONFIG_SPICE
    g_strlcpy(remote_bin_path, link_path, strlen(link_path) - strlen(file_name) - 2);
    g_strlcat(remote_bin_path, "remote/bin/", PATH_MAX);
#endif
}

int get_number_of_processors(void)
{
    int num_processors = 0;

    num_processors = sysconf(_SC_NPROCESSORS_ONLN);
    if (num_processors < 1) {
        num_processors = 1;
    }
    TRACE("Number of processors : %d\n", num_processors);

    return num_processors;
}

void print_system_info_os(void)
{
    INFO("* Linux\n");

    INFO("* LibPNG Version : %s\n", PNG_LIBPNG_VER_STRING);

    /* depends on building */
    INFO("* QEMU build machine linux kernel version : (%d, %d, %d)\n",
        LINUX_VERSION_CODE >> 16,
        (LINUX_VERSION_CODE >> 8) & 0xff,
        LINUX_VERSION_CODE & 0xff);

     /* depends on launching */
    struct utsname host_uname_buf;
    if (uname(&host_uname_buf) == 0) {
        INFO("* Host machine uname : %s %s %s %s %s\n",
            host_uname_buf.sysname, host_uname_buf.nodename,
            host_uname_buf.release, host_uname_buf.version,
            host_uname_buf.machine);
    }

    struct sysinfo sys_info;
    if (sysinfo(&sys_info) == 0) {
        INFO("* Total Ram : %llu kB, Free: %llu kB\n",
            sys_info.totalram * (unsigned long long)sys_info.mem_unit / 1024,
            sys_info.freeram * (unsigned long long)sys_info.mem_unit / 1024);
    }

    /* get linux distribution information */
    INFO("* Linux distribution infomation :\n");
    char const *const lsb_release_cmd = "lsb_release -d -r -c";
    gchar *buffer = NULL;
    gint buffer_size = strlen(lsb_release_cmd) + 1;

    buffer = g_malloc(buffer_size);

    g_snprintf(buffer, buffer_size, "%s", lsb_release_cmd);

    if (system(buffer) < 0) {
        INFO("system function command '%s' \
                returns error !", buffer);
    }
    g_free(buffer);

    /* pci device description */
    INFO("* Host PCI devices :\n");
    char const *const lspci_cmd = "lspci";
    buffer_size = strlen(lspci_cmd) + 1;

    buffer = g_malloc(buffer_size);

    g_snprintf(buffer, buffer_size, "%s", lspci_cmd);

    fflush(stdout);
    if (system(buffer) < 0) {
        INFO("system function command '%s' \
                returns error !", buffer);
    }
    g_free(buffer);
}

#ifdef CONFIG_SPICE
#define PID_MAX_COUNT 256
const char *execution_file_websocket = "websockify.py";
const char *execution_file_node = "node";
const char *node_proc_name = "emulator-x86-web";

void get_process_id(char const *process_name, char *first_param, int *pid, int *pscount)
{
    char cmdline[2048], dir_name[255];
    int total_len = 0, current_len = 0;
    struct dirent *dir_entry_p;
    DIR *dir_p;
    FILE *fp;
    char *mptr;

    dir_p = opendir("/proc/");
    while (NULL != (dir_entry_p = readdir(dir_p))) {
        /* Checking for numbered directories */
        if (strspn(dir_entry_p->d_name, "0123456789") == strlen(dir_entry_p->d_name)) {
            strcpy(dir_name, "/proc/");
            strcat(dir_name, dir_entry_p->d_name);
            strcat(dir_name, "/cmdline");

            fp = fopen(dir_name, "rb");
            if (fp == NULL) {
                continue;
            }

            total_len = 0;
            memset(cmdline, 0, sizeof(cmdline));
            while (!feof(fp)) {
                cmdline[total_len++] = fgetc(fp);
            }

            fclose(fp);
            current_len = strlen(cmdline);
            mptr = cmdline;
            do {
                if (strstr(mptr, process_name) != NULL) {
                    if (!first_param || strstr(&cmdline[current_len + 1], first_param) != NULL) {
                        if (sizeof(pid) < *pscount + 1) {
                            WARN("PID array size is not enough.\n");
                            return;
                        }
                        pid[*pscount] = atoi(dir_entry_p->d_name);
                        INFO("get_process_id(%s %s) :Found. id = %d\n", process_name, first_param, pid[*pscount]);
                        (*pscount)++;
                    }
                    break;
                }

                mptr = &cmdline[current_len + 1];
                current_len += strlen(mptr) + 1;
            } while (current_len < total_len);
        }
    }

    closedir(dir_p);
    if (*pscount == 0) {
        INFO("get_process_id(%s %s) : id = 0 (could not find process)\n", process_name, first_param);
    }
}

void execute_websocket(int port)
{
    char const *remote_bin_dir = get_remote_bin_path();
    char const *relative_path = "../websocket/";
    char websocket_path[strlen(remote_bin_dir) + strlen(execution_file_websocket) + strlen(relative_path) + 1];
    int ret = -1;
    char local_port[32];
    char websocket_port[16];

    memset(websocket_port, 0, sizeof(websocket_port));
    sprintf(websocket_port, "%d", port);

    memset(local_port, 0, sizeof(local_port));
    sprintf(local_port, "localhost:%d", get_emul_spice_port());

    memset(websocket_path, 0, sizeof(websocket_path));
    sprintf(websocket_path, "%s%s%s", remote_bin_dir, relative_path, execution_file_websocket);

    INFO("Exec [%s %s %s]\n", websocket_path, websocket_port, local_port);

    ret = execl(websocket_path, execution_file_websocket, websocket_port, local_port, (char *)0);
    if (ret == 127) {
        WARN("Can't execute websocket.\n");
    } else if (ret == -1) {
        WARN("Fork error!\n");
    }
}

void execute_nodejs(void)
{
    char const *remote_bin_dir = get_remote_bin_path();
    char const *relative_path = "../web-viewer/bin/tty.js";
    char webviewer_script[strlen(remote_bin_dir) + strlen(relative_path) + 1];
    char nodejs_path[strlen(remote_bin_dir) + strlen(execution_file_node) + 1];
    int ret = -1;

    memset(webviewer_script, 0, sizeof(webviewer_script));
    sprintf(webviewer_script, "%s%s", remote_bin_dir, relative_path);

    memset(nodejs_path, 0, sizeof(nodejs_path));
    sprintf(nodejs_path, "%s%s", remote_bin_dir, execution_file_node);

    INFO("Exec [%s %s]\n", nodejs_path, webviewer_script);

    ret = execl(nodejs_path, execution_file_node, webviewer_script, (char *)0);
    if (ret == 127) {
        WARN("Can't execute node server.\n");
    } else if (ret == -1) {
        WARN("Fork error!\n");
    }
}

void clean_websocket_port(int signal)
{
    char websocket_port[16];
    memset(websocket_port, 0, sizeof(websocket_port));
    sprintf(websocket_port, "%d", get_emul_websocket_port());

    int pscount = 0, i = 0;
    int pid[PID_MAX_COUNT];

    memset(pid, 0, PID_MAX_COUNT);
    get_process_id(execution_file_websocket, websocket_port, pid, &pscount);
    if (pscount > 0) {
        for (i = 0; i < pscount; i++) {
            INFO("Will be killed PID: %d\n", pid[i]);
            kill(pid[i], signal);
        }
    }
}

static void websocket_notify_exit(Notifier *notifier, void *data)
{
    clean_websocket_port(SIGTERM);
}

static void nodejs_notify_exit(Notifier *notifier, void *data)
{
    int pscount = 0, i = 0;
    int pid[PID_MAX_COUNT];

    memset(pid, 0, sizeof(pid));
    get_process_id("spicevmc", NULL, pid, &pscount);
    if (pscount == 1) {
        INFO("Detected the last spice emulator.\n");
        pid[0] = 0;
        pscount = 0;
        get_process_id(node_proc_name, NULL, pid, &pscount);
        for (i = 0; i < pscount; i++) {
            INFO("Will be killed %s, PID: %d\n", node_proc_name, pid[i]);
            kill(pid[i], SIGTERM);
        }
    }
}

static Notifier websocket_exit = { .notify = websocket_notify_exit };
static Notifier nodejs_exit = { .notify = nodejs_notify_exit };

void websocket_init(void)
{
    int pscount = 0;
    char websocket_port[16];
    int pid[PID_MAX_COUNT];

    memset(websocket_port, 0, sizeof(websocket_port));
    sprintf(websocket_port, "%d", get_emul_websocket_port());

    memset(pid, 0, sizeof(pid));
    get_process_id(execution_file_websocket, websocket_port, pid, &pscount);
    emulator_add_exit_notifier(&websocket_exit);

    if (pscount == 0) {
        int pid = fork();
        if (pid == 0) {
            setsid();
            execute_websocket(get_emul_websocket_port());
        }
    } else {
       INFO("Aleady running websokify %s localhost:%d\n", websocket_port, get_emul_spice_port());
    }
}

void nodejs_init(void)
{
    int pscount = 0;
    int pid[PID_MAX_COUNT];

    memset(pid, 0, sizeof(pid));
    get_process_id(node_proc_name, NULL, pid, &pscount);
    emulator_add_exit_notifier(&nodejs_exit);

    if (pscount == 0) {
        int pid = fork();
        if (pid == 0) {
            setsid();
            execute_nodejs();
        }
    } else {
       INFO("Aleady running node server.\n");
    }
}
#endif

bool make_sdcard_lock_os(char *sdcard)
{
    return make_sdcard_lock_posix(sdcard);
}


int remove_sdcard_lock_os(char *sdcard)
{
    return remove_sdcard_lock_posix(sdcard);
}
