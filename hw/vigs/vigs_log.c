/*
 * vigs
 *
 * Copyright (c) 2000 - 2013 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Stanislav Vorobiov <s.vorobiov@samsung.com>
 * Jinhyung Jo <jinhyung.jo@samsung.com>
 * YeongKyoon Lee <yeongkyoon.lee@samsung.com>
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

#include "vigs_log.h"
#include "qemu/osdep.h"
#include "qemu-common.h"
#include <glib/gprintf.h>

/* "OFF", "ERROR", "WARN", "INFO", "DEBUG", "TRACE" */
static const char g_log_level_acronym[vigs_log_level_max + 1] = {
    '-', 'E', 'W', 'I', 'D', 'T'
};

static vigs_log_level g_log_level = vigs_log_level_off;

static size_t vigs_log_print_current_time(char *buf, size_t buf_size)
{
#ifdef _WIN32
    struct tm *ptm = NULL;
#else
    struct tm tm;
#endif
    qemu_timeval tv = { 0, 0 };
    time_t ti;
    size_t ret_size;

    qemu_gettimeofday(&tv);
    ti = tv.tv_sec;

#ifdef _WIN32
    ptm = localtime(&ti);
    ret_size = strftime(buf, buf_size, "%H:%M:%S", ptm);
#else
    localtime_r(&ti, &tm);
    ret_size = strftime(buf, buf_size, "%H:%M:%S", &tm);
#endif
    ret_size += g_snprintf(buf + ret_size, buf_size - ret_size,
                           ".%03ld", (long)tv.tv_usec/1000);
    return ret_size;
}

void vigs_log_init(void)
{
    char *level_str = getenv("VIGS_DEBUG");
    int level = level_str ? atoi(level_str) : vigs_log_level_info;

    if (level < 0) {
        g_log_level = vigs_log_level_off;
    } else if (level > vigs_log_level_max) {
        g_log_level = (vigs_log_level)vigs_log_level_max;
    } else {
        g_log_level = (vigs_log_level)level;
    }
}

void vigs_log_cleanup(void)
{
    g_log_level = vigs_log_level_off;
}

void vigs_log_event(vigs_log_level log_level,
                    const char *func,
                    int line,
                    const char *format, ...)
{
    va_list args;
    size_t ret_size;
    char log_buf[2048];

    ret_size = vigs_log_print_current_time(log_buf, sizeof(log_buf));
    ret_size += g_snprintf(log_buf + ret_size,
                           sizeof(log_buf) - ret_size,
                           "|%5d|%1c|%10s|%4d|%s:%d",
                           qemu_get_thread_id(),
                           g_log_level_acronym[log_level],
                           "vigs",
                           line,
                           func,
                           line);
    if (format) {
        va_start(args, format);
        ret_size += g_snprintf(log_buf + ret_size,
                               sizeof(log_buf) - ret_size, " - ");
        ret_size += g_vsnprintf(log_buf + ret_size,
                                sizeof(log_buf) - ret_size, format, args);
        va_end(args);
    }
    g_fprintf(stderr, "%s\n", log_buf);
}

bool vigs_log_is_enabled_for_level(vigs_log_level log_level)
{
    return log_level <= g_log_level;
}
