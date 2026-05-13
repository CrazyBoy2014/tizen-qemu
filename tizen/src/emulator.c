/*
 * Emulator
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * SeokYeon Hwang <syeon.hwang@samsung.com>
 * MunKyu Im <munkyu.im@samsung.com>
 * GiWoong Kim <giwoong.kim@samsung.com>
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

#include <stdlib.h>
#include <getopt.h>
#include <libgen.h>

#include "qemu/osdep.h"
#include "qemu/config-file.h"
#include "qemu/sockets.h"
#include "qemu/error-report.h"

/* #include "build_info.h" */
#include "emulator.h"
#include "emul_state.h"
#include "emulator_options.h"
/* #include "util/error_handler.h" */
#include "util/osutil.h"
#include "util/net_helper.h"
#include "ecs/ecs.h"
#include "util/device_hotplug.h"
#include "util/exported_strings.h"
#ifdef CONFIG_WIN32
#include <windows.h>
#include <sddl.h>
#endif
#ifdef CONFIG_QT
#include <qt5_supplement.h>
#endif

#ifdef CONFIG_SDL
#include <SDL.h>
#endif

#ifdef CONFIG_DARWIN
#include "ns_event.h"
int thread_running = 1; /* Check if we need exit main */
#endif

#include "util/new_debug_ch.h"
DECLARE_DEBUG_CHANNEL(main);

#define ARGS_LIMIT  128
char *maru_kernel_cmdline;

char tizen_target_path[PATH_MAX];

int _qemu_argc;
char **_qemu_argv;

char* launch_conf_file_path;

void emulator_add_exit_notifier(Notifier *notify)
{
    qemu_add_exit_notifier(notify);
}

static void emulator_notify_exit(Notifier *notifier, void *data)
{
    int i;
    for (i = 0; i < _qemu_argc; ++i) {
        g_free(_qemu_argv[i]);
    }
    reset_variables();

    LOG_INFO("Exit emulator...\n");
}

static Notifier emulator_exit = { .notify = emulator_notify_exit };

static void print_options_info(void)
{
    int i;

    fprintf(stdout, "qemu args: =========================================\n");
    for (i = 0; i < _qemu_argc; ++i) {
        fprintf(stdout, "\"%s\" ", _qemu_argv[i]);
    }
    fprintf(stdout, "\n====================================================\n");

    fflush(stdout);
}

static int emulator_main(int argc, char *argv[])
{
    int c = 0;
    int qemu_arg_index = 0;

    _qemu_argv = g_malloc(sizeof(char*) * ARGS_LIMIT);

    // parse arguments
    // prevent the error message for undefined options
    opterr = 0;

    while (c != -1) {
        static struct option long_options[] = {
            {"conf",        required_argument,  0,  'c' },
            {"qemu",        required_argument,  0,  'q' },
            {0,             0,                  0,  0   }
        };

        c = getopt_long(argc, argv, "c:q:", long_options, NULL);

        if (c == -1)
            break;

        switch (c) {
        case '?':
            set_variable(argv[optind - 1], argv[optind], true);
            break;
        case 'c':
            if (optind == 3) {
                // "--conf" should be a first argument
                launch_conf_file = g_strdup(optarg);
            }
            break;
        case 'q':
            c = -1;
            qemu_arg_index = optind - 1;
            break;
        default:
            break;
        }
    }

    if (!launch_conf_file && qemu_arg_index == 0) {
        char *executable = basename(argv[0]);
        fprintf(stderr, "Usage: %s {-c|--conf} conf_file [--<key> <value>]...\n"
                        "       %*s [{-q|--qemu} <QEMU_ARGS>...]\n",
                        executable, (int)strlen(executable), "");
        fprintf(stderr, "       %s {-q|--qemu} <QEMU_ARGS>...\n",
                        executable);

        return -1;
    }

    // load configurations
    _qemu_argc = 0;
    _qemu_argv[_qemu_argc++] = g_strdup(argv[0]);

    set_bin_path_os(_qemu_argv[0]);

    if (launch_conf_file) {
        if (!g_file_test(launch_conf_file, G_FILE_TEST_EXISTS)) {
            fprintf(stderr, "conf_file(%s) does not exist.\n", launch_conf_file);
            return -1;
        }

        make_vm_lock_os(g_path_get_dirname(launch_conf_file));
        if (!load_conf(launch_conf_file)) {
            return -1;
        }

        launch_conf_file_path = g_strdup(launch_conf_file);

        // assemble arguments for qemu
        if (!assemble_emulator_args(&_qemu_argc, _qemu_argv)) {
            return -1;
        }
    }

    // if "--qemu" is specified, we should respect specified args
    if (qemu_arg_index > 0) {
        while (qemu_arg_index < argc) {
            _qemu_argv[_qemu_argc++] = g_strdup(argv[qemu_arg_index++]);
        }
    }

    emulator_add_exit_notifier(&emulator_exit);

    LOG_INFO("Start emulator...\n");
    print_options_info();

    LOG_INFO("qemu main start...\n");
    return 0;
}

#if defined (CONFIG_LINUX)
int tizen_main(int argc, char *argv[])
{
    /* init_error_handler(); */
    return emulator_main(argc, argv);
}
#elif defined (CONFIG_WIN32)
int tizen_main(int argc, char *argv[])
{
    if (!check_integrity_level_and_respawn()) {
        /* init_error_handler(); */
        return emulator_main(argc, argv);
    }
    return 0;
}
#else
int tizen_main(int argc, char *argv[])
{
    /* init_error_handler(); */
    return emulator_main(argc, argv);
}
#endif
