/*
 * Emulator
 *
 * Copyright (C) 2012, 2013 Samsung Electronics Co., Ltd. All rights reserved.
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
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

/**
  @file     osutil-win32.c
  @brief    Collection of utilities for win32
 */

#include <png.h>
#include "emulator_common.h"
#include "osutil.h"
#include "emulator.h"
#include "emul_state.h"
#include "sdb.h"
#include "emulator_options.h"

#ifndef CONFIG_WIN32
#error
#endif

#include <windows.h>
#include "qemu/error-report.h"

#include "debug_ch.h"
MULTI_DEBUG_CHANNEL (emulator, osutil);

static HANDLE g_hMapFile;
static char *g_pBuf;

static char g_sdcard[256] = {0,};
static sdcard_info info;

void check_vm_lock_os(void)
{
    uint32_t port;
    char *base_port = NULL;
    char *pBuf;
    HANDLE hMapFile;

    for (port = 26100; port < 26200; port += 10) {
        base_port = g_strdup_printf("%d", port);
        hMapFile = OpenFileMapping(FILE_MAP_READ, TRUE, base_port);
        if (hMapFile == NULL) {
            INFO("port %s is not used.\n", base_port);
            continue;
        } else {
            pBuf = (char *)MapViewOfFile(hMapFile, FILE_MAP_READ, 0, 0, 50);
            if (pBuf == NULL) {
                ERR("Could not map view of file (%d).\n", GetLastError());
                CloseHandle(hMapFile);
            }

            if (strcmp(pBuf, get_drive_image_file()) == 0) {
                error_report("Can not execute this VM. "
                    "The same name is running now.");
                UnmapViewOfFile(pBuf);
                CloseHandle(hMapFile);
                free(base_port);
                exit(0);
            } else {
                UnmapViewOfFile(pBuf);
            }
        }

        CloseHandle(hMapFile);
        free(base_port);
    }
}

static void remove_vm_lock_os(void)
{
    if (g_pBuf != NULL) {
        UnmapViewOfFile(g_pBuf);
    }
    if (g_hMapFile != NULL) {
        CloseHandle(g_hMapFile);
    }
}

static void notify_remove_lock(Notifier *notifier, void *data)
{
    remove_vm_lock_os();
}

static Notifier remove_lock = { .notify = notify_remove_lock };

void make_vm_lock_os(void)
{
    char *port_in_use;
    char *shared_memory;
    int base_port;

    check_vm_lock_os();

    base_port = get_emul_vm_base_port();
    shared_memory = g_strdup_printf("%s", get_drive_image_file());
    port_in_use =  g_strdup_printf("%d", base_port);
    g_hMapFile = CreateFileMapping(
                 INVALID_HANDLE_VALUE, /* use paging file */
                 NULL,                 /* default security */
                 PAGE_READWRITE,       /* read/write access */
                 0,                /* maximum object size (high-order DWORD) */
                 50,               /* maximum object size (low-order DWORD) */
                 port_in_use);         /* name of mapping object */
    if (g_hMapFile == NULL) {
        ERR("Could not create file mapping object (%d).\n", GetLastError());
        return;
    }

    g_pBuf = MapViewOfFile(g_hMapFile, FILE_MAP_ALL_ACCESS, 0, 0, 50);
    if (g_pBuf == NULL) {
        ERR("Could not map view of file (%d).\n", GetLastError());
        CloseHandle(g_hMapFile);
        return;
    }

    CopyMemory((PVOID)g_pBuf, shared_memory, strlen(shared_memory));
    free(port_in_use);
    free(shared_memory);

    emulator_add_exit_notifier(&remove_lock);
}

void set_bin_path_os(char const *const exec_argv)
{
    char link_path[PATH_MAX] = { 0, };
    char bin_path_os[PATH_MAX] = { 0, };
    char *file_name = NULL;

    if (!GetModuleFileName(NULL, link_path, PATH_MAX)) {
        return;
    }

    file_name = g_strrstr(link_path, "\\");
    g_strlcpy(bin_path_os, link_path, strlen(link_path) - strlen(file_name) + 1);
    g_strlcat(bin_path_os, "\\", PATH_MAX);

    bin_path = g_strdup(bin_path_os);
}

int get_number_of_processors(void)
{
    SYSTEM_INFO sysi;
    int num_processors = 0;

    GetSystemInfo(&sysi);
    TRACE("Processor type: %d, Core number: %d\n",
        sysi.dwProcessorType, sysi.dwNumberOfProcessors);

    num_processors = sysi.dwNumberOfProcessors;
    if (num_processors < 1) {
        num_processors = 1;
    }

    return num_processors;
}

// FIXME
OSVERSIONINFO osvi;

void print_system_info_os(void)
{
    INFO("* Windows\n");

    INFO("* LibPNG Version : %s\n", PNG_LIBPNG_VER_STRING);

    /* Retrieves information about the current os */
    ZeroMemory(&osvi, sizeof(OSVERSIONINFO));
    osvi.dwOSVersionInfoSize = sizeof(OSVERSIONINFO);

    if (GetVersionEx(&osvi)) {
        INFO("* MajorVersion : %d, MinorVersion : %d, BuildNumber : %d, "
            "PlatformId : %d, CSDVersion : %s\n", osvi.dwMajorVersion,
            osvi.dwMinorVersion, osvi.dwBuildNumber,
            osvi.dwPlatformId, osvi.szCSDVersion);
    }

    /* Retrieves information about the current system */
    SYSTEM_INFO sysi;
    ZeroMemory(&sysi, sizeof(SYSTEM_INFO));

#if 0
    GetSystemInfo(&sysi);
    INFO("* Processor type : %d, Number of processors : %d\n",
            sysi.dwProcessorType, sysi.dwNumberOfProcessors);
#endif
    get_number_of_processors();

    MEMORYSTATUSEX memInfo;
    memInfo.dwLength = sizeof(MEMORYSTATUSEX);
    GlobalMemoryStatusEx(&memInfo);
    INFO("* Total Ram : %llu kB, Free: %lld kB\n",
            memInfo.ullTotalPhys / 1024, memInfo.ullAvailPhys / 1024);
}

bool make_sdcard_lock_os(char *sdcard)
{
    char *lock_file = g_strdup_printf("%s-%d.lck", sdcard, getpid());

    HANDLE hFile = CreateFile(lock_file, GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_DELETE,
            0,
            CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_DELETE_ON_CLOSE,
            NULL);

    if (hFile == INVALID_HANDLE_VALUE) {
        ERR("file open error : (%d)\n", GetLastError());
        if (GetLastError() == ERROR_SHARING_VIOLATION) {
            if (strcmp(g_sdcard, sdcard) == 0) {
                INFO("try to mount same sdcard!\n");
            }
            return false;
        }
        return true;
    }
    INFO("Get file lock: %s\n", lock_file);
    strncpy(g_sdcard, sdcard, strlen(sdcard));
    info.handle = hFile;
    return true;

}

int remove_sdcard_lock_os(char *sdcard)
{
    char *lock_file = g_strdup_printf("%s-%d.lck", sdcard, getpid());
    HANDLE hFile2;
    hFile2 = CreateFile(lock_file, GENERIC_READ,
            0,
            NULL,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            NULL);
    /* to check if previous lock exists */
    if (hFile2 == INVALID_HANDLE_VALUE) {
        ERR("CreateFile() error : (%d)\n", GetLastError());
        if (GetLastError() == ERROR_SHARING_VIOLATION) {
            if (strncmp(g_sdcard, sdcard, strlen(sdcard)) != 0) {
                INFO("not same sdcard!!!\n");
                return ERR_UNLCK;
            }

            INFO("unlock success: %s\n", lock_file);
            g_sdcard[0] = '\0';
            CloseHandle(info.handle);
            return ERR_SUCCESS;
        } else {
            return ERR_UNLCK;
        }
    } else {
        ERR("lockfile exists but, it is not locked.\n");
        CloseHandle(hFile2);
        return ERR_UNLCK;
    }
}

typedef BOOL (WINAPI *LPFN_ISWOW64PROCESS) (HANDLE, PBOOL);

#ifndef _WIN64
static int is_wow64(void)
{
    int result = 0;
    LPFN_ISWOW64PROCESS fnIsWow64Process;

    /* IsWow64Process is not available on all supported versions of Windows.
       Use GetModuleHandle to get a handle to the DLL that contains the function
       and GetProcAddress to get a pointer to the function if available. */

    fnIsWow64Process = (LPFN_ISWOW64PROCESS)GetProcAddress(
        GetModuleHandle(TEXT("kernel32")), "IsWow64Process");

    if (!fnIsWow64Process) {
        WARN("GetProcAddress(IsWow64Process) failed, %s return false\n",
             __func__);
        return 0;
    }
    /* No need to handle error,
       just check whether is this WoW64 process */
    fnIsWow64Process(GetCurrentProcess(), &result);

    return result;
}
#endif

/* Gets the JavaHome path from the windows registry.
   Must call the RegOpenKeyEx by using the following flag.
   For details, "http://stackoverflow.com/questions/10533421/
   accessing-64-bit-registry-from-32-bit-application" */
#define MY_KEY_WOW64_64KEY 0x0100
void get_java_path_win32(const char **java_path)
{
#ifdef _WIN64
    *java_path = "javaw.exe";
#else
    LONG res;
    HKEY hKey;
    char strKey[PATH_MAX] = {0};
    char strVersion[PATH_MAX] = {0};
    char strJavaHome[PATH_MAX] = {0};
    DWORD dwBufLen = PATH_MAX;
    static char wow64_java_path[PATH_MAX];

    // we should try it no matter what happens
    *java_path = "javaw.exe";

    if (!is_wow64()) {
        return;
    }

    if (wow64_java_path[0] != '\0') {
        *java_path = wow64_java_path;
        return;
    }

    g_strlcpy(strKey, "SOFTWARE\\JavaSoft\\Java Runtime Environment", PATH_MAX);

    /* Opens above key to query the current version */
    res = RegOpenKeyEx(HKEY_LOCAL_MACHINE,
                       strKey,
                       0,
                       KEY_QUERY_VALUE |
                       MY_KEY_WOW64_64KEY,
                       &hKey);
    if (res != ERROR_SUCCESS) {
        WARN("Java Runtime Environment key not found\n");
        goto javahome_not_found;
    }

    /* Queries for the current version */
    res = RegQueryValueEx(hKey,
                          "CurrentVersion",
                          NULL,
                          NULL,
                          (LPBYTE)strVersion,
                          &dwBufLen);
    RegCloseKey(hKey);
    if (res != ERROR_SUCCESS) {
        WARN("JRE CurrentVersion not found\n");
        goto javahome_not_found;
    }

    /* Adds the current version to the key */
    g_strlcat(strKey, "\\", PATH_MAX);
    g_strlcat(strKey, strVersion, PATH_MAX);

    /* Opens above key to query the JavaHome */
    res = RegOpenKeyEx(HKEY_LOCAL_MACHINE,
                       strKey,
                       0,
                       KEY_QUERY_VALUE |
                       MY_KEY_WOW64_64KEY,
                       &hKey);
    if (res == ERROR_SUCCESS) {
        /* Queries for the JavaHome */
        dwBufLen = PATH_MAX;
        RegQueryValueEx(hKey, "JavaHome", NULL,
                        NULL, (LPBYTE)strJavaHome, &dwBufLen);
    }
    RegCloseKey(hKey);

javahome_not_found:
    if (strJavaHome[0] == '\0') {
        dwBufLen = GetEnvironmentVariable("JAVA_HOME",
                                          strJavaHome,
                                          PATH_MAX);
        if (dwBufLen == 0) {
            WARN("There is no JavaHome\n");
            // try it with "javaw.exe"
            return;
        }
    }
    g_sprintf(wow64_java_path, "\"%s\\bin\\javaw.exe\"", strJavaHome);
    INFO("JavaHome: %s\n", wow64_java_path);

    *java_path = wow64_java_path;
#endif
}
