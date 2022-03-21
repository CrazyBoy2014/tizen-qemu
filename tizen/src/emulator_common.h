/*
 * Emulator
 *
 * Copyright (C) 2011, 2012 Samsung Electronics Co., Ltd. All rights reserved.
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
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA 02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

/**
 * @file emulator_common.h
 * @brief - header file that covers maru common features
 */

#ifndef __EMULATOR_COMMON_H__
#define __EMULATOR_COMMON_H__

#include "qemu/osdep.h"
#include "qemu-common.h"

#ifdef CONFIG_DARWIN
#include "sys/syslimits.h"
#endif

#if defined (CONFIG_LINUX)
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <sys/epoll.h>
#endif

#if defined(CONFIG_WIN32)
#if defined(__MINGW64_VERSION_MAJOR)
#define __MINGW_W64__
#endif
#include <sddl.h>
#endif


#endif /* __EMULATOR_COMMON_H__ */
