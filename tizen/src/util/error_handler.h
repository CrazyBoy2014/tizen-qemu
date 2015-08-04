/*
 * Error handler
 *
 * Copyright (C) 2015 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * SeokYeon Hwang <syeon.hwang@samsung.com>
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


#ifndef __ERROR_HANDLER_H__
#define __ERROR_HANDLER_H__

#include "tizen/src/skin/maruskin_client.h"

// deprecated
/* TODO: define macro for fair of definition */
/* This enum must match the table definition */
enum {
    /* 0 */ MARU_EXIT_UNKNOWN = 0,
    /* 1 */ MARU_EXIT_MEMORY_EXCEPTION,
    /* 2 */ MARU_EXIT_KERNEL_FILE_EXCEPTION,
    /* 3 */ MARU_EXIT_BIOS_FILE_EXCEPTION,
    /* 4 */ MARU_EXIT_SKIN_SERVER_FAILED,
    /* 5 */ MARU_EXIT_HB_TIME_EXPIRED,
    /* add here.. */
    MARU_EXIT_NORMAL
};

void init_error_handler(void);
// deprecated
void register_exit_message(int status, char const *format, ...);
// deprecated
char *get_canonical_path(char const *const path);

#endif /* __ERROR_HANDLER_H__ */
