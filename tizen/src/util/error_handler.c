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

/* The MSDN says as followed in "Updated Platform Support" page,
   (https://msdn.microsoft.com/en-us/library/windows/desktop/
    ms681408(v=vs.85).aspx)
    "Where necessary, the DbgHelp library has been widened to support both 32-
     and 64-bit Windows. The original function and structure definitions are
     still in DbgHelp.h, but there are also updated versions of these
     definitions that are compatible with 64-bit Windows. If you use the updated
     functions in your code, it can be compiled for both 32- and 64-bit Windows.
     Your code will also be more efficient, since the original functions simply
     call the updated functions to perform the work."
    However, using the updated functinos does not work on the Windows 32-bit.
    IMHO, in the MinGW cross compile environment rather than the Visual Studio
    it does not compile correctly.
    Thus, use explicitly.
*/
static void dump_backtrace(void *ptr)
{
#ifdef _WIN64
    STACKFRAME64 frame;
#else
    STACKFRAME frame;
#endif
    int i;
    DWORD image;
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

    SymInitialize(hProcess, NULL, TRUE);

#ifdef _WIN64
    ZeroMemory(&frame, sizeof(STACKFRAME64));
    image = IMAGE_FILE_MACHINE_AMD64;
    frame.AddrPC.Offset = context.Rip;
    frame.AddrPC.Mode = AddrModeFlat;
    frame.AddrFrame.Offset = context.Rbp;
    frame.AddrFrame.Mode = AddrModeFlat;
    frame.AddrStack.Offset = context.Rsp;
    frame.AddrStack.Mode = AddrModeFlat;
#else
    ZeroMemory(&frame, sizeof(STACKFRAME));
    image = IMAGE_FILE_MACHINE_I386;
    frame.AddrPC.Offset = context.Eip;
    frame.AddrPC.Mode = AddrModeFlat;
    frame.AddrFrame.Offset = context.Ebp;
    frame.AddrFrame.Mode = AddrModeFlat;
    frame.AddrStack.Offset = context.Esp;
    frame.AddrStack.Mode = AddrModeFlat;
#endif

    i = 0;
    while (1) {
#ifdef _WIN64
        BOOL result = StackWalk64(image, hProcess, hThread,
                                  &frame, &context, NULL,
                                  SymFunctionTableAccess64,
                                  SymGetModuleBase64, NULL);
#else
        BOOL result = StackWalk(image, hProcess, hThread,
                                &frame, &context, NULL,
                                SymFunctionTableAccess,
                                SymGetModuleBase, NULL);
#endif
        if (!result) {
            break;
        }
        TCHAR buffer[sizeof(SYMBOL_INFO) + (MAX_SYM_NAME - 1) * sizeof(TCHAR)];
        PSYMBOL_INFO pSymbol = (PSYMBOL_INFO)buffer;
        pSymbol->SizeOfStruct = sizeof(SYMBOL_INFO);
        pSymbol->MaxNameLen = MAX_SYM_NAME;
        DWORD64 displacement = 0;
        TCHAR pFileName[MAX_PATH] = {0, };
#ifdef _WIN64
        DWORD64 dwBase = SymGetModuleBase64(hProcess, frame.AddrPC.Offset);
#else
        DWORD dwBase = SymGetModuleBase(hProcess, frame.AddrPC.Offset);
#endif
        if (dwBase) {
            HMODULE hModule = (HMODULE)((DWORD_PTR)dwBase);
            if (!GetModuleFileNameA(hModule, pFileName, MAX_PATH)) {
                snprintf(pFileName, MAX_PATH, "Unknown Module");
            }
        }
        /* TODO: take the symbols for the static functions
                 without import .pdb */
        if (SymFromAddr(hProcess,
                        frame.AddrPC.Offset,
                        &displacement, pSymbol)) {
#ifdef _WIN64
            LOG_INFO("#%04d 0x%016I64x in %s from %s\n",
#else
            LOG_INFO("#%04d 0x%08x in %s from %s\n",
#endif
                        i, frame.AddrPC.Offset, pSymbol->Name, pFileName);
        } else {
#ifdef _WIN64
            LOG_INFO("#%04d 0x%016I64x in ???????? from %s\n",
#else
            LOG_INFO("#%04d 0x%08x in ???????? from %s\n",
#endif
                        i, frame.AddrPC.Offset, pFileName);
        }
        i++;
    }
    SymCleanup(hProcess);
}

static WINAPI LONG
maru_unhandled_exception_filter(LPEXCEPTION_POINTERS pException)
{
#ifdef _WIN64
    LOG_SEVERE("Exception occurred: Code[0x%x], Address[0x%016I64x]\n",
#else
    LOG_SEVERE("Exception occurred: Code[0x%x], Address[0x%08x]\n",
#endif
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

    LOG_INFO("Backtrace depth is %d\n", ndepth);
    for (i = 0; i < ndepth; i++) {
        LOG_INFO("#%04d %s\n", i, syms[i]);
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
