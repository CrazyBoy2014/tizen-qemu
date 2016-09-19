/*
 * Error handler
 *
 * Copyright (C) 2015 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Jinhyung Jo <jinhyung.jo@samsung.com>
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

#include "qemu/osdep.h"
#include "qemu-common.h"

#ifdef CONFIG_WIN32
#include <windows.h>
#include <dbghelp.h>
#else
#include <execinfo.h>
#endif

#include "qemu/error-report.h"

#include "error_handler.h"
#include "emulator_common.h"
#include "emulator.h"

#ifdef CONFIG_QT
#include "qt5_error_report.h"
#endif

#include "new_debug_ch.h"

DECLARE_DEBUG_CHANNEL(backtrace);

bool print_backtrace_at_normal_exit_enabled;

void enable_print_backtrace_at_normal_exit(void)
{
    print_backtrace_at_normal_exit_enabled = true;
}

#ifdef CONFIG_WIN32
static LPTOP_LEVEL_EXCEPTION_FILTER prevExceptionFilter;

/* Windows 32 bit */
#ifndef _WIN64
struct frame_layout {
    void *pNext;
    void *pReturnAddr;
};

static HMODULE get_module_handle(void *dwAddress)
{
    MEMORY_BASIC_INFORMATION Buffer;
    return VirtualQuery((LPCVOID)dwAddress, &Buffer, sizeof(Buffer))
            ? (HMODULE)Buffer.AllocationBase : (HMODULE)0;
}

static void dump_backtrace(void *ptr)
{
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
        pTopFrame = (void *)((PCONTEXT)pContext)->Ebp;
    }

    if (pTopFrame == NULL) {
        LOG_INFO("ebp is null, skip this for now\n");
        return ;
    }

    nCount = 0;
    currentFrame.pNext = ((struct frame_layout *)pTopFrame)->pNext;
    currentFrame.pReturnAddr = ((struct frame_layout *)pTopFrame)->pReturnAddr;
    pCurrentFrame = (struct frame_layout *)pTopFrame;

    if (pContext) {
        memset(module_buf, 0, sizeof(module_buf));
        hModule = get_module_handle((void *)((PCONTEXT)pContext)->Eip);
        if (hModule) {
            if (!GetModuleFileNameA(hModule, module_buf, sizeof(module_buf))) {
                memset(module_buf, 0, sizeof(module_buf));
            }
        }
        LOG_SEVERE("#%04d 0x%08x from %s\n",
                   nCount, ((PCONTEXT)pContext)->Eip, module_buf);
        nCount++;
    }

    while (1) {
        if (((void *)pCurrentFrame < pTopFrame)
            || ((void *)pCurrentFrame >= (void *)0xC0000000)
            || !currentFrame.pReturnAddr) {
            break;
        }

        memset(module_buf, 0, sizeof(module_buf));
        hModule = get_module_handle(currentFrame.pReturnAddr);
        if (hModule) {
            if (!GetModuleFileNameA(hModule, module_buf, sizeof(module_buf))) {
                memset(module_buf, 0, sizeof(module_buf));
            }
        }
        LOG_SEVERE("#%04d 0x%08x from %s\n",
                   nCount, currentFrame.pReturnAddr, module_buf);

        if (!ReadProcessMemory(GetCurrentProcess(), currentFrame.pNext,
            (void *)&currentFrame, sizeof(struct frame_layout), NULL)) {
            break;
        }
        pCurrentFrame = (struct frame_layout *)pCurrentFrame->pNext;

        nCount++;
    }
}

#else

/* Windows 64 bit */
static void dump_backtrace(void *ptr)
{
    int i;
    DWORD image;
    STACKFRAME64 frame;
    CONTEXT context;
    HANDLE hProcess = GetCurrentProcess();
    HANDLE hThread = GetCurrentThread();

    if (!ptr) {
        ZeroMemory(&context, sizeof(CONTEXT));
        context.ContextFlags = CONTEXT_FULL;
        RtlCaptureContext(&context);
    } else {
        CopyMemory(&context, ptr, sizeof(CONTEXT));
    }

    SymSetOptions(SYMOPT_LOAD_LINES);
    SymInitialize(hProcess, NULL, TRUE);

    ZeroMemory(&frame, sizeof(STACKFRAME64));
    image = IMAGE_FILE_MACHINE_AMD64;
    frame.AddrPC.Offset = context.Rip;
    frame.AddrPC.Mode = AddrModeFlat;
    frame.AddrFrame.Offset = context.Rbp;
    frame.AddrFrame.Mode = AddrModeFlat;
    frame.AddrStack.Offset = context.Rsp;
    frame.AddrStack.Mode = AddrModeFlat;

    i = 0;
    while (1) {
        BOOL result = StackWalk64(image, hProcess, hThread,
                                  &frame, &context, NULL,
                                  SymFunctionTableAccess64,
                                  SymGetModuleBase64, NULL);
        if (!result) {
            break;
        }
        TCHAR buffer[sizeof(SYMBOL_INFO) + MAX_SYM_NAME * sizeof(TCHAR)];
        PSYMBOL_INFO pSymbol = (PSYMBOL_INFO)buffer;
        pSymbol->SizeOfStruct = sizeof(SYMBOL_INFO);
        pSymbol->MaxNameLen = MAX_SYM_NAME;
        DWORD64 displacement = 0;
        TCHAR pFileName[MAX_PATH] = {0, };
        DWORD64 dwBase = SymGetModuleBase64(hProcess, frame.AddrPC.Offset);
        if (dwBase) {
            HMODULE hModule = (HMODULE)((DWORD_PTR)dwBase);
            if (!GetModuleFileNameA(hModule, pFileName, MAX_PATH)) {
                snprintf(pFileName, MAX_PATH, "Unknown Module");
            }
        }
        if (SymFromAddr(hProcess,
                        frame.AddrPC.Offset,
                        &displacement, pSymbol)) {
            LOG_SEVERE("#%04d 0x%016x in %s from %s\n",
                        i, frame.AddrPC.Offset, pSymbol->Name, pFileName);
        } else {
            LOG_SEVERE("#%04d 0x%016x in ???????? from %s\n",
                        i, frame.AddrPC.Offset, pFileName);
        }
        i++;
    }
    SymCleanup(hProcess);
}
#endif

static WINAPI LONG
maru_unhandled_exception_filter(LPEXCEPTION_POINTERS pException)
{
    LOG_SEVERE("Exception occurred: Code[0x%x], Address[0x%016x]\n",
               pException->ExceptionRecord->ExceptionCode,
               pException->ExceptionRecord->ExceptionAddress);

    dump_backtrace(pException->ContextRecord);

    return EXCEPTION_CONTINUE_SEARCH;
}

static void register_exception_handler(void)
{
    prevExceptionFilter =
        SetUnhandledExceptionFilter(maru_unhandled_exception_filter);
}

#else /* END FOR WINDOWS, START FOR LINUX & DARWIN */

/* prevent an interrupt by another signal */
QemuMutex siglock;
/* uses in case SIGSEGV */
struct sigaction old_sa;

/* Print 'backtrace' */
static void dump_backtrace(void *ptr)
{
    int i;
    void *trace[1024];
    int ndepth = backtrace(trace, 1024);
    char **syms = backtrace_symbols(trace, ndepth);

    LOG_SEVERE("Backtrace depth is %d\n", ndepth);
    for (i = 0; i < ndepth; i++) {
        LOG_SEVERE("#%04d %s\n", i, syms[i]);
    }
    free(syms);
}

static void maru_sighandler(int sig)
{
    LOG_SEVERE("Got signal: %d(%s)\n", sig, strsignal(sig));

    qemu_mutex_lock(&siglock);
    dump_backtrace(NULL);
    qemu_mutex_unlock(&siglock);
    qemu_mutex_destroy(&siglock);
    if (sig == SIGSEGV) {
        sigaction(SIGSEGV, &old_sa, NULL);
        raise(SIGSEGV);
    }
}

static void register_exception_handler(void)
{
    void *trace[1];
    struct sigaction sa;

    /* make dummy call to explicitly load glibc library */
    backtrace(trace, 1);

    qemu_mutex_init(&siglock);
    sa.sa_handler = maru_sighandler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    /* store previous signal action */
    sigaction(SIGSEGV, &sa, &old_sa);
    sigaction(SIGBUS, &sa, NULL);
    sigaction(SIGILL, &sa, NULL);
    sigaction(SIGFPE, &sa, NULL);
    sigaction(SIGABRT, &sa, NULL);
    /* main thread only */
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);
}
#endif  /* END FOR LINUX & DARWIN */

static void handle_error_at_exit(void)
{
    if (print_backtrace_at_normal_exit_enabled) {
        LOG_INFO("Stack backtrace for tracing...\n");
        LOG_INFO("This is not an error\n");
        dump_backtrace(NULL);
    }
}

#define MAX_MESSAGE_LEN 2048
static size_t message_len;
static char message[MAX_MESSAGE_LEN];

static void report(const char *fmt, va_list ap)
{
    char *new_message = g_strdup_vprintf(fmt, ap);
    message_len = g_strlcat(message, new_message, MAX_MESSAGE_LEN);
    g_free(new_message);

    /* We are waiting for '\n' */
    if (message[message_len - 1] == '\n') {
#ifdef CONFIG_QT
        start_qt5_msgbox(CRITICAL_ICON, message);
#endif

        message[0] = '\0';
        message_len = 0;
    }
}

static ErrorReporter error_reporter = {
    .report = report
};

void init_error_handler(void)
{
    register_exception_handler();
    add_error_reporter(&error_reporter);

    atexit(handle_error_at_exit);
}
