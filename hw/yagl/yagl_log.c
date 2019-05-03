/*
 * yagl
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

#include "yagl_log.h"
#include "qemu-common.h"
#include <glib/gprintf.h>

/* "OFF", "ERROR", "WARN", "INFO", "DEBUG", "TRACE" */
static const char g_log_level_acronym[yagl_log_level_max + 1] = {
   '-', 'E', 'W', 'I', 'D', 'T'
};

static struct {
    const char *datatype;
    const char *format;
} g_datatype_to_format[] = {
    { "EGLboolean", "%u" },
    { "EGLenum", "0x%x" },
    { "EGLint", "%d" },
    { "yagl_host_handle", "%u" },
    { "yagl_winsys_id", "%u" },
    { "uint32_t", "%u" },
    { "int", "%d" },
    { "GLenum", "0x%x" },
    { "GLuint", "%u" },
    { "GLbitfield", "%u" },
    { "GLclampf", "%f" },
    { "GLfloat", "%f" },
    { "GLint", "%d" },
    { "GLsizei", "%d" },
    { "GLclampx", "%d" },
    { "GLfixed", "%d" },
    { "GLboolean", "%" PRIu8 },
    { "GLchar", "%" PRIi8 },
    { "GLintptr", "%ld" },
    { "GLsizeiptr", "%ld" },
#if TARGET_LONG_SIZE == 4
    { "target_ulong", "0x%X" }
#elif TARGET_LONG_SIZE == 8
    { "target_ulong", "0x%" PRIX64 }
#else
#error TARGET_LONG_SIZE undefined
#endif
};

static yagl_log_level g_log_level = yagl_log_level_off;
static char **g_log_facilities_match;
static char **g_log_facilities_no_match;
static bool g_log_func_trace;

static const char *yagl_log_datatype_to_format(const char *type)
{
    unsigned int i;

    if (strchr(type, '*')) {
        return "%p";
    }

    for (i = 0;
         i < sizeof(g_datatype_to_format)/sizeof(g_datatype_to_format[0]);
         ++i) {
        if (strcmp(g_datatype_to_format[i].datatype, type) == 0) {
            return g_datatype_to_format[i].format;
        }
    }

    return NULL;
}

static size_t yagl_log_print_current_time(char *buf, size_t buf_size)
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

/*
 * Simple asterisk pattern matcher.
 */
static bool yagl_log_match(const char *str, const char *expr)
{
    while (*str && *expr) {
        /*
         * Swallow '**'.
         */

        while ((*expr == '*') &&
               (*(expr + 1) == '*')) {
            ++expr;
        }

        if (*expr == '*') {
            if (!*(expr + 1)) {
                /*
                 * Last '*' always matches.
                 */

                return true;
            }

            /*
             * Search for symbol after the asterisk.
             */

            while (*str && (*str != *(expr + 1))) {
                ++str;
            }

            if (!*str) {
                /*
                 * Reached the end, didn't find symbol following asterisk,
                 * no match.
                 */

                return false;
            }

            /*
             * Jump to the symbol after the one that's after asterisk.
             */

            ++str;
            expr += 2;
        } else {
            /*
             * No asterisk, exact match.
             */

            if (*str != *expr) {
                return false;
            }

            ++str;
            ++expr;
        }
    }

    /*
     * Remaining '*' always match.
     */

    while (*expr == '*') {
        ++expr;
    }

    return (*str == 0) && (*expr == 0);
}

void yagl_log_init(void)
{
    char *level_str = getenv("YAGL_DEBUG");
    int level = level_str ? atoi(level_str) : yagl_log_level_trace;
    char *facilities;
    char *func_trace;

    if (level < 0) {
        g_log_level = yagl_log_level_off;
    } else if (level > yagl_log_level_max) {
        g_log_level = (yagl_log_level)yagl_log_level_max;
    } else {
        g_log_level = (yagl_log_level)level;
    }

    facilities = getenv("YAGL_DEBUG_FACILITIES");

    if (facilities) {
        char *tmp_facilities = facilities;
        int i = 0, num_match = 0, num_no_match = 0;

        while (1) {
            char *tmp = strchr(tmp_facilities, ',');

            if (!tmp) {
                break;
            }

            if (tmp - tmp_facilities > 0) {
                ++i;
            }

            tmp_facilities = tmp + 1;
        }

        if (strlen(tmp_facilities) > 0) {
            ++i;
        }

        g_log_facilities_match = g_malloc0((i + 1) * sizeof(char *));
        g_log_facilities_no_match = g_malloc0((i + 1) * sizeof(char *));

        tmp_facilities = facilities;

        while (1) {
            char *tmp = strchr(tmp_facilities, ',');

            if (!tmp) {
                break;
            }

            if (tmp - tmp_facilities > 0) {
                if (*tmp_facilities == '^') {
                    if ((tmp - tmp_facilities - 1) > 0) {
                        g_log_facilities_no_match[num_no_match] =
                                        g_strndup(tmp_facilities + 1,
                                                  tmp - tmp_facilities - 1);
                        ++num_no_match;
                    }
                } else {
                    g_log_facilities_match[num_match] =
                                        g_strndup(tmp_facilities,
                                                  tmp - tmp_facilities);
                    ++num_match;
                }
            }

            tmp_facilities = tmp + 1;
        }

        if (strlen(tmp_facilities) > 0) {
            if (*tmp_facilities == '^') {
                if ((strlen(tmp_facilities) - 1) > 0) {
                    g_log_facilities_no_match[num_no_match] =
                                                g_strdup(tmp_facilities + 1);
                    ++num_no_match;
                }
            } else {
                g_log_facilities_match[num_match] = g_strdup(tmp_facilities);
                ++num_match;
            }
        }

        g_log_facilities_no_match[num_no_match] = NULL;
        g_log_facilities_match[num_match] = NULL;

        if (!num_no_match) {
            g_free(g_log_facilities_no_match);
            g_log_facilities_no_match = NULL;
        }

        if (!num_match) {
            g_free(g_log_facilities_match);
            g_log_facilities_match = NULL;
        }
    }

    func_trace = getenv("YAGL_DEBUG_FUNC_TRACE");

    g_log_func_trace = func_trace ? (atoi(func_trace) > 0) : false;
}

void yagl_log_cleanup(void)
{
    int i;
    g_log_level = yagl_log_level_off;
    if (g_log_facilities_no_match) {
        for (i = 0; g_log_facilities_no_match[i]; ++i) {
            g_free(g_log_facilities_no_match[i]);
            g_log_facilities_no_match[i] = NULL;
        }
        g_free(g_log_facilities_no_match);
        g_log_facilities_no_match = NULL;
    }
    if (g_log_facilities_match) {
        for (i = 0; g_log_facilities_match[i]; ++i) {
            g_free(g_log_facilities_match[i]);
            g_log_facilities_match[i] = NULL;
        }
        g_free(g_log_facilities_match);
        g_log_facilities_match = NULL;
    }
    g_log_func_trace = 0;
}

void yagl_log_event(yagl_log_level log_level,
                    yagl_pid process_id,
                    yagl_tid thread_id,
                    const char *facility,
                    int line,
                    const char *format, ...)
{
    va_list args;
    size_t ret_size;
    char log_buf[2048];

    ret_size = yagl_log_print_current_time(log_buf, sizeof(log_buf));
    ret_size += g_snprintf(log_buf + ret_size,
                           sizeof(log_buf) - ret_size,
                           "|%5d|%1c|%10s|%4d|[%u/%u] %s:%d",
                           qemu_get_thread_id(),
                           g_log_level_acronym[log_level],
                           "yagl",
                           line,
                           process_id,
                           thread_id,
                           facility,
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

void yagl_log_func_enter(yagl_pid process_id,
                         yagl_tid thread_id,
                         const char *func,
                         int line,
                         const char *format, ...)
{
    va_list args;
    size_t ret_size;
    char log_buf[2048];

    ret_size = yagl_log_print_current_time(log_buf, sizeof(log_buf));
    ret_size += g_snprintf(log_buf + ret_size,
                           sizeof(log_buf) - ret_size,
                           "|%5d|%1c|%10s|%4d|[%u/%u] {{{ %s(",
                           qemu_get_thread_id(),
                           g_log_level_acronym[yagl_log_level_trace],
                           "yagl",
                           line,
                           process_id,
                           thread_id,
                           func);
    if (format) {
        va_start(args, format);
        ret_size += g_vsnprintf(log_buf + ret_size,
                                sizeof(log_buf) - ret_size, format, args);
        va_end(args);
    }
    g_fprintf(stderr, "%s):%d\n", log_buf, line);
}

void yagl_log_func_exit(yagl_pid process_id,
                        yagl_tid thread_id,
                        const char *func,
                        int line,
                        const char *format, ...)
{
    va_list args;
    size_t ret_size;
    char log_buf[2048];

    ret_size = yagl_log_print_current_time(log_buf, sizeof(log_buf));
    ret_size += g_snprintf(log_buf + ret_size,
                           sizeof(log_buf) - ret_size,
                           "|%5d|%1c|%10s|%4d|[%u/%u] }}} %s:%d",
                           qemu_get_thread_id(),
                           g_log_level_acronym[yagl_log_level_trace],
                           "yagl",
                           line,
                           process_id,
                           thread_id,
                           func,
                           line);
    if (format) {
        va_start(args, format);
        ret_size += g_snprintf(log_buf + ret_size,
                               sizeof(log_buf) - ret_size, " = ");
        ret_size += g_vsnprintf(log_buf + ret_size,
                                sizeof(log_buf) - ret_size, format, args);
        va_end(args);
    }
    g_fprintf(stderr, "%s\n", log_buf);
}

void yagl_log_func_enter_split(yagl_pid process_id,
                               yagl_tid thread_id,
                               const char *func,
                               int line,
                               int num_args, ...)
{
    char format[1025] = { '\0' };
    va_list args;
    size_t ret_size;
    char log_buf[2048];

    ret_size = yagl_log_print_current_time(log_buf, sizeof(log_buf));
    ret_size += g_snprintf(log_buf + ret_size,
                           sizeof(log_buf) - ret_size,
                           "|%5d|%1c|%10s|%4d|[%u/%u] {{{ %s(",
                           qemu_get_thread_id(),
                           g_log_level_acronym[yagl_log_level_trace],
                           "yagl",
                           line,
                           process_id,
                           thread_id,
                           func);

    if (num_args > 0) {
        int i;
        bool skip = false;

        va_start(args, num_args);

        for (i = 0; i < num_args;) {
            const char *arg_format =
                        yagl_log_datatype_to_format(va_arg(args,
                                                           const char *));
            const char *arg_name;

            if (!arg_format) {
                skip = true;
                break;
            }

            arg_name = va_arg(args, const char *);

            strcat(format, arg_name);
            strcat(format, " = ");
            strcat(format, arg_format);

            ++i;

            if (i < num_args) {
                strcat(format, ", ");
            }
        }

        if (skip) {
            ret_size += g_snprintf(log_buf + ret_size,
                                   sizeof(log_buf) - ret_size, "...");

        } else {
            ret_size += g_vsnprintf(log_buf + ret_size,
                                    sizeof(log_buf) - ret_size, format, args);
        }

        va_end(args);
    }

    g_fprintf(stderr, "%s):%d\n", log_buf, line);
}

void yagl_log_func_exit_split(yagl_pid process_id,
                              yagl_tid thread_id,
                              const char *func,
                              int line,
                              const char *datatype, ...)
{
    va_list args;
    size_t ret_size;
    char log_buf[2048];

    ret_size = yagl_log_print_current_time(log_buf, sizeof(log_buf));
    ret_size += g_snprintf(log_buf + ret_size,
                           sizeof(log_buf) - ret_size,
                           "|%5d|%1c|%10s|%4d|[%u/%u] }}} %s:%d",
                           qemu_get_thread_id(),
                           g_log_level_acronym[yagl_log_level_trace],
                           "yagl",
                           line,
                           process_id,
                           thread_id,
                           func,
                           line);

    if (datatype) {
        const char *format = yagl_log_datatype_to_format(datatype);
        if (format) {
            ret_size += g_snprintf(log_buf + ret_size,
                                   sizeof(log_buf) - ret_size, " = ");

            va_start(args, datatype);
            ret_size += g_vsnprintf(log_buf + ret_size,
                                    sizeof(log_buf) - ret_size, format, args);
            va_end(args);
        }
    }

    g_fprintf(stderr, "%s\n", log_buf);
}

bool yagl_log_is_enabled_for_level(yagl_log_level log_level)
{
    return log_level <= g_log_level;
}

bool yagl_log_is_enabled_for_facility(const char *facility)
{
    int i;
    bool res = false;

    if (g_log_facilities_match) {
        for (i = 0; g_log_facilities_match[i]; ++i) {
            if (yagl_log_match(facility, g_log_facilities_match[i])) {
                res = true;
                break;
            }
        }
    } else {
        res = true;
    }

    if (res && g_log_facilities_no_match) {
        for (i = 0; g_log_facilities_no_match[i]; ++i) {
            if (yagl_log_match(facility, g_log_facilities_no_match[i])) {
                res = false;
                break;
            }
        }
    }

    return res;
}

bool yagl_log_is_enabled_for_func_tracing(void)
{
    return g_log_func_trace;
}
