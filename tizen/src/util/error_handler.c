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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <glib.h>

#include "qemu-common.h"

#ifdef CONFIG_WIN32
#include <windows.h>
#else
#include <execinfo.h>
#endif

#include "qemu/error-report.h"

#include "error_handler.h"
#include "emulator_common.h"
#include "emulator.h"
#include "skin/maruskin_client.h"

#include "debug_ch.h"

MULTI_DEBUG_CHANNEL(qemu, backtrace);

#ifdef CONFIG_JAVA_UI
#include "skin/maruskin_client.h"
#endif

#ifdef CONFIG_QT
#include "qt5_error_report.h"
#endif

#if defined(CONFIG_WIN32)
static LPTOP_LEVEL_EXCEPTION_FILTER prevExceptionFilter;
#elif defined(CONFIG_LINUX)
static pthread_spinlock_t siglock;
#endif

bool print_backtrace_at_normal_exit_enabled = false;

/* Print 'backtrace' */
#ifdef _WIN32
struct frame_layout {
    void *pNext;
    void *pReturnAddr;
};

static char *get_filename_from_path(char *path_buf)
{
    char *ret_slash;
    char *ret_rslash;

    ret_slash = strrchr(path_buf, '/');
    ret_rslash = strrchr(path_buf, '\\');

    if (ret_slash || ret_rslash) {
        if (ret_slash > ret_rslash) {
            return ret_slash + 1;
        } else{
            return ret_rslash + 1;
        }
    }

    return path_buf;
}


static HMODULE get_module_handle(void *dwAddress)
{
    MEMORY_BASIC_INFORMATION Buffer;
    return VirtualQuery((LPCVOID) dwAddress, &Buffer, sizeof(Buffer))
            ? (HMODULE) Buffer.AllocationBase : (HMODULE) 0;
}
#endif

static void dump_backtrace(void *ptr, int depth)
{
#ifdef _WIN32
    int nCount;
    void *pTopFrame;
    struct frame_layout currentFrame;
    struct frame_layout *pCurrentFrame;

    char module_buf[1024];
    HMODULE hModule;

    PCONTEXT pContext = ptr;
    if (!pContext) {
        __asm__ __volatile__ ("movl   %%ebp, %0" : "=m" (pTopFrame));
    } else {
#ifdef _WIN64
        pTopFrame = (void *)((PCONTEXT)pContext)->Rbp;
#else
        pTopFrame = (void *)((PCONTEXT)pContext)->Ebp;
#endif
    }

    if (pTopFrame == NULL) {
        INFO("ebp is null, skip this for now\n");
        return ;
    }

    nCount = 0;
    currentFrame.pNext = ((struct frame_layout *)pTopFrame)->pNext;
    currentFrame.pReturnAddr = ((struct frame_layout *)pTopFrame)->pReturnAddr;
    pCurrentFrame = (struct frame_layout *)pTopFrame;

    ERR("\nBacktrace Dump Start :\n");
    if (pContext) {
        memset(module_buf, 0, sizeof(module_buf));
#ifdef _WIN64
        hModule = get_module_handle((void *)((PCONTEXT)pContext)->Rip);
#else
        hModule = get_module_handle((void *)((PCONTEXT)pContext)->Eip);
#endif
        if (hModule) {
            if (!GetModuleFileNameA(hModule, module_buf, sizeof(module_buf))) {
                memset(module_buf, 0, sizeof(module_buf));
            }
        }
#ifdef _WIN64
        ERR("[%02d]Addr = 0x%p : %s\n", nCount, ((PCONTEXT)pContext)->Rip, get_filename_from_path(module_buf));
#else
        ERR("[%02d]Addr = 0x%p : %s\n", nCount, ((PCONTEXT)pContext)->Eip, get_filename_from_path(module_buf));
#endif
        nCount++;
    }

    while (1) {
        if (((void *)pCurrentFrame < pTopFrame)
            || ((void *)pCurrentFrame >= (void *)0xC0000000)) {
            break;
        }

        memset(module_buf, 0, sizeof(module_buf));
        hModule = get_module_handle(currentFrame.pReturnAddr);
        if (hModule) {
            if (!GetModuleFileNameA(hModule, module_buf, sizeof(module_buf))) {
                memset(module_buf, 0, sizeof(module_buf));
            }
        }
        ERR("[%02d]Addr = 0x%p : %s\n", nCount, currentFrame.pReturnAddr, get_filename_from_path(module_buf));

    if (!ReadProcessMemory(GetCurrentProcess(), currentFrame.pNext,
            (void *)&currentFrame, sizeof(struct frame_layout), NULL)) {
            break;
        }
        pCurrentFrame = (struct frame_layout *)pCurrentFrame->pNext;

        if (depth) {
            if (!--depth) {
                break;
            }
        }
        nCount++;
    }
#else
    void *trace[1024];
    int ndepth = backtrace(trace, 1024);
    ERR("Backtrace depth is %d.\n", ndepth);

    backtrace_symbols_fd(trace, ndepth, fileno(stderr));
#endif
}

static void handle_error_at_exit(void)
{
    if (print_backtrace_at_normal_exit_enabled) {
        INFO("Stack backtrace for tracing...\n");
        INFO("This is not an error.\n");
        dump_backtrace(NULL, 0);
    }
}

void enable_print_backtrace_at_normal_exit(void) {
    print_backtrace_at_normal_exit_enabled = true;
}

#ifdef CONFIG_WIN32
static WINAPI LONG maru_unhandled_exception_filter(LPEXCEPTION_POINTERS pExceptionInfo){
    char module_buf[1024];

    // print system information again
    print_system_info();

    DWORD dwException = pExceptionInfo->ExceptionRecord->ExceptionCode;
    ERR("%d\n ", (int)dwException);

    PEXCEPTION_RECORD pExceptionRecord;
    HMODULE hModule;
    PCONTEXT pContext;

    pExceptionRecord = pExceptionInfo->ExceptionRecord;

    memset(module_buf, 0, sizeof(module_buf));
    hModule = get_module_handle(pExceptionRecord->ExceptionAddress);
    if(hModule){
        if(!GetModuleFileNameA(hModule, module_buf, sizeof(module_buf))){
            memset(module_buf, 0, sizeof(module_buf));
        }
    }

    ERR("Exception [%X] occured at %s:0x%08x\n",
        pExceptionRecord->ExceptionCode,
        get_filename_from_path(module_buf),
        pExceptionRecord->ExceptionAddress
       );

    pContext = pExceptionInfo->ContextRecord;
    dump_backtrace(pContext, 0);
    _exit(0);
    //return EXCEPTION_CONTINUE_SEARCH;
}
#endif

#ifdef CONFIG_LINUX
static void maru_sighandler(int sig)
{
    ERR("Got signal %d\n", sig);
    // print system information again
    print_system_info();

    pthread_spin_lock(&siglock);
    dump_backtrace(NULL, 0);
    pthread_spin_unlock(&siglock);
    _exit(0);
}
#endif


#ifndef CONFIG_DARWIN
static void register_exception_handler(void)
{
 #ifdef CONFIG_WIN32
    prevExceptionFilter = SetUnhandledExceptionFilter(maru_unhandled_exception_filter);
 #else // LINUX
    void *trace[1];
    struct sigaction sa;

    // make dummy call to explicitly load glibc library
    backtrace(trace, 1);

    pthread_spin_init(&siglock,0);
    sa.sa_handler = (void*) maru_sighandler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGBUS, &sa, NULL);
    sigaction(SIGILL, &sa, NULL);
    sigaction(SIGFPE, &sa, NULL);
    sigaction(SIGABRT, &sa, NULL);
    // main thread only
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);
 #endif
}
#else // CONFIG_DARWIN
static void register_exception_handler(void)
{
    // TODO: Exception handling on darwin
}
#endif

#define MAX_MESSAGE_LEN 2048
static size_t message_len;
static char message[MAX_MESSAGE_LEN];

static void report(const char *fmt, va_list ap)
{
    char *new_message = g_strdup_vprintf(fmt, ap);
    message_len = g_strlcat(message, new_message, MAX_MESSAGE_LEN);
    g_free(new_message);

    // We are wating for '\n'
    if (message[message_len - 1] == '\n') {
#ifdef CONFIG_QT
        if (display_type == DT_MARU_QT_ONSCREEN ||
            display_type == DT_MARU_QT_OFFSCREEN) {
            start_qt5_msgbox(CRITICAL_ICON, message);
        }
#endif
#ifdef CONFIG_JAVA_UI
        if (display_type == DT_MARU_SDL ||
            display_type == DT_MARU_SHM) {
            start_simple_client(message);
        }
#endif
        message[0] = '\0';
        message_len = 0;
    }
}

static ErrorReporter error_reporter =
    { .report = report };

void init_error_handler(void) {
    register_exception_handler();
    add_error_reporter(&error_reporter);

    atexit(handle_error_at_exit);
}
