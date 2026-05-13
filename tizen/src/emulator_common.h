/**
 * @file emulator_common.h
 * @brief - header file that covers maru common features
 */

#ifndef __EMULATOR_COMMON_H__
#define __EMULATOR_COMMON_H__

#include <string.h>
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <glib/gprintf.h>
#include <limits.h>
#include <errno.h>
#include "config-host.h"

#ifdef CONFIG_DARWIN
#include "sys/syslimits.h"
#endif

#ifdef CONFIG_WIN32
#if defined(__MINGW64_VERSION_MAJOR)
#define __MINGW_W64__
#endif
#endif

#if !defined(PATH_MAX)
#if defined(MAX_PATH)
#define PATH_MAX    MAX_PATH
#else
#define PATH_MAX    256
#endif
#endif

#endif /* __EMULATOR_COMMON_H__ */
