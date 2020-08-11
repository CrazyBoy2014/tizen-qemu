/*
 * yagl
 *
 * Copyright (c) 2000 - 2020 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Stanislav Vorobiov <s.vorobiov@samsung.com>
 * Jinhyung Jo <jinhyung.jo@samsung.com>
 * YeongKyoon Lee <yeongkyoon.lee@samsung.com>
 * Lukasz Kostyra <l.kostyra@samsung.com>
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

#include "yagl_util.h"

#ifdef CONFIG_WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <sys/syscall.h>

#ifdef CONFIG_DARWIN
#define SYSCALL_GET_TID SYS_thread_selfid
#else
#define SYSCALL_GET_TID SYS_gettid
#endif

#endif

yagl_pid yagl_get_pid(void)
{
#ifdef CONFIG_WIN32
    return (yagl_pid)GetCurrentProcessId();
#else
    return (yagl_pid)getpid();
#endif
}

yagl_tid yagl_get_tid(void)
{
#ifdef CONFIG_WIN32
    return (yagl_tid)GetCurrentThreadId();
#else
    return (yagl_tid)syscall(SYSCALL_GET_TID);
#endif
}
