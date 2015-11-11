/*
 * Qt Error Report
 *
 * Copyright (C) 2015 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Jihye Won <jihye.won1@samsung.com>
 * GiWoong Kim <giwoong.kim@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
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
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA 02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

#include "qt5_error_report.h"
#include <glib.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include "debug_ch.h"
#include "emul_state.h"

#ifdef CONFIG_WIN32
#include <process.h>
#endif

#define MAX_MESSAGE_LEN 2048

MULTI_DEBUG_CHANNEL(qemu, qt5_msgbox);

static const char * const icon_types[] = {
    "0", "1", "2", "3", "4"};

char *get_app_path(void)
{
    const char *bin_dir = get_bin_path();
    int bin_len = strlen(bin_dir);
    const char *app_name = "qt5_msgbox";
    int app_len = strlen(app_name);
    int app_path_len = bin_len + app_len + 3;
    char *tmp_path = (char *)g_malloc0(app_path_len);
    strcpy(tmp_path, bin_dir);
    strcat(tmp_path, app_name);
    tmp_path[app_path_len - 1] = '\0';

    INFO("qt5_msgbox path : %s\n", tmp_path);
    return tmp_path;
}

void start_qt5_msgbox(qt5_msgbox_icon icon, const char *message)
{
    INFO("qt5_msgbox starts... \n");

#ifdef CONFIG_WIN32
    if (message[0] == '\n' && strlen(message) == 1) {
#else
    if (message[0] == '\n' && strnlen(message, MAX_MESSAGE_LEN) == 1) {
#endif
        ERR("The message has only a new-line character. \n" );
        return;
    }

    char *app_path = get_app_path();
    const char *title = "Emulator";
    const char *argv[] = {app_path, icon_types[icon], title, message, NULL};

#ifdef CONFIG_WIN32
    if (_spawnv(P_NOWAIT, app_path, (const char * const *) argv) == -1) {
        ERR("qt5_msgbox can not be executed. \n");
        g_free(app_path);
        return;
    }
#else
    pid_t child_pid = fork();
    if (child_pid == 0) {
        if (execvp(app_path, (char * const *) argv) == -1) {
            ERR("qt5_msgbox can not be executed. \n");
            g_free(app_path);
            return;
        }
        exit(0);
    } else if (child_pid == -1) {
        ERR("child process for qt5_msgbox can not be created. \n");
        g_free(app_path);
        return;
    }
#endif
    g_free(app_path);
}
