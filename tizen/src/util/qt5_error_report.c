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
#include <stdio.h>
#include <windows.h>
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
    strncpy(tmp_path, bin_dir, (size_t)app_path_len);
    strncat(tmp_path, app_name, (size_t)app_path_len);
    tmp_path[app_path_len - 1] = '\0';

    INFO("qt5_msgbox path : %s\n", tmp_path);
    return tmp_path;
}

void start_qt5_msgbox(qt5_msgbox_icon icon, const char *message)
{
    INFO("qt5_msgbox starts... \n");

    if (message[0] == '\n' && message[1] == '\0') {
        WARN("The message has only a new-line character. \n" );
        return;
    }

    char *app_path = get_app_path();
    const char *title = "Emulator";

#ifdef CONFIG_WIN32
    char *arg = g_strdup_printf("%s.exe %s %s %s", app_path, icon_types[icon], title, message);

    PROCESS_INFORMATION process_info;
    STARTUPINFO startup_info;
    ZeroMemory(&startup_info, sizeof(startup_info));
    startup_info.cb = sizeof startup_info;

    if (!CreateProcess(NULL,               // No module name (use command line)
                    arg,                   // Command line
                    NULL,                  // Process handle not inheritable
                    NULL,                  // Thread handle not inheritable
                    FALSE,                 // Set handle inheritance to FALSE
                    CREATE_NEW_PROCESS_GROUP,  // Process Creation Flags
                    NULL,                  // Use parent's environment block
                    NULL,                  // USe parent's starting directory
                    &startup_info,         // Pointer to STARTUPINFO structure
                    &process_info)         // Pointer to PROCESS_INFORMATION structure
    ) {
        ERR("qt5_msgbox can not be executed. (%d) \n", GetLastError());
        g_free(app_path);
        g_free(arg);
        return;
    }

    // Close process and thread handles
    CloseHandle(process_info.hProcess);
    CloseHandle(process_info.hThread);
    g_free(arg);
#else
    const char *argv[] = {app_path, icon_types[icon], title, message, NULL};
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
