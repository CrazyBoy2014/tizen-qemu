/*
 * osutil
 *
 * Copyright (C) 2012 - 2016 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * SeokYeon Hwang <syeon.hwang@samsung.com>
 * MunKyu Im <munkyu.im@samsung.com>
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

#include "png.h"
#include "emulator_common.h"
#include "osutil.h"
#include "emulator.h"
#include "emul_state.h"
#include "debug_ch.h"
#include "maru_err_table.h"
#include "sdb.h"

#ifndef CONFIG_WIN32
#error
#endif

#include <windows.h>

MULTI_DEBUG_CHANNEL (emulator, osutil);

static HANDLE lock_file = INVALID_HANDLE_VALUE;
static char *lock_filename = NULL;

static char g_sdcard[256] = {0,};
static sdcard_info info;
static const char *pactempfile = ".autoproxy";

static void remove_vm_lock_os(void)
{
    g_free(lock_filename);
    lock_filename = NULL;

    if (lock_file == INVALID_HANDLE_VALUE) {
        return;
    }

    CloseHandle(lock_file);
    lock_file = INVALID_HANDLE_VALUE;
}

static void notify_remove_lock(Notifier *notifier, void *data)
{
    remove_vm_lock_os();
}

static Notifier remove_lock = { .notify = notify_remove_lock };

/*
On Windows, emulator will stop before checking lock because platform
image file and kernel log file are aleady opened with exclusive write
lock by pre-executed emulator. But it is still useful for
emulator-manager.
*/
void make_vm_lock_os(gchar *vm_path)
{
    g_assert(lock_file == INVALID_HANDLE_VALUE);
    g_assert(lock_filename == NULL);

    lock_filename = g_strdup_printf("%s\\%s", vm_path, VMLOCK_FILE);

    if (g_mkdir_with_parents(g_path_get_dirname(lock_filename), 0777)) {
        ERR("Cannot create directory for lock file: %ld\n",
                    GetLastError());
    }
    lock_file = CreateFile(lock_filename,
                           GENERIC_READ | GENERIC_WRITE,
                           0,       // No share
                           NULL,
                           CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL | FILE_FLAG_DELETE_ON_CLOSE,
                           NULL);
    if (lock_file == INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();
        // On Windows, the file opened by CreateFile has exclusive lock
        // naturally unless FILE_SHARE_* attribute is set.
        if (error == ERROR_SHARING_VIOLATION) {
            maru_register_exit_msg(MARU_EXIT_UNKNOWN,
                    "Cannot execute this VM.\n"
                    "The same VM may be running now.");
            exit(1);
        }

        ERR("Failed to create lock file: %0xlx\n", error);
    }

    emulator_add_exit_notifier(&remove_lock);
}

void set_bin_path_os(char const *const exec_argv)
{
    gchar link_path[PATH_MAX] = { 0, };
    gchar *file_name = NULL;

    if (!GetModuleFileName(NULL, link_path, PATH_MAX)) {
        return;
    }

    file_name = g_strrstr(link_path, "\\");
    g_strlcpy(bin_path, link_path, strlen(link_path) - strlen(file_name) + 1);

    g_strlcat(bin_path, "\\", PATH_MAX);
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

void print_system_info_os(void)
{
    INFO("* Windows\n");

    INFO("* LibPNG Version : %s\n", PNG_LIBPNG_VER_STRING);

    /* Retrieves information about the current os */
    OSVERSIONINFO osvi;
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

static int get_auto_proxy(BYTE *url, char *http_proxy, char *https_proxy, char *ftp_proxy, char *socks_proxy)
{
    char type[DEFAULTBUFLEN];
    char proxy[DEFAULTBUFLEN];
    char line[DEFAULTBUFLEN];
    FILE *fp_pacfile;
    char *p = NULL;

    INFO("pac address: %s\n", (char *)url);
    download_url((char *)url);

    fp_pacfile = fopen(pactempfile, "r");
    if (fp_pacfile != NULL) {
        while(fgets(line, DEFAULTBUFLEN, fp_pacfile) != NULL) {
            if ( (strstr(line, "return") != NULL) && (strstr(line, "if") == NULL)) {
                INFO("line found %s", line);
                sscanf(line, "%*[^\"]\"%s %s", type, proxy);
            }
        }

        if (g_str_has_prefix(type, DIRECT)) {
            INFO("auto proxy is set to direct mode\n");
            fclose(fp_pacfile);
        } else if (g_str_has_prefix(type, PROXY)) {
            INFO("auto proxy is set to proxy mode\n");
            INFO("type: %s, proxy: %s\n", type, proxy);
            p = strtok(proxy, "\";");
            if (p != NULL) {
                INFO("auto proxy to set: %s\n",p);
                strcpy(http_proxy, p);
                strcpy(https_proxy, p);
                strcpy(ftp_proxy, p);
                strcpy(socks_proxy, p);
            }
            fclose(fp_pacfile);
        } else {
            ERR("pac file is not wrong! It could be the wrong pac address or pac file format\n");
            fclose(fp_pacfile);
        }
    } else {
        ERR("fail to get pacfile fp\n");
        return -1;
    }

    remove(pactempfile);

    return 0;
}

void get_host_proxy_os(char *http_proxy, char *https_proxy, char *ftp_proxy, char *socks_proxy)
{
    HKEY hKey;
    int nRet;
    LONG lRet;
    BYTE *proxyenable, *proxyserver;
    char *p;
    char *real_proxy;
    BYTE *url = NULL;

    DWORD dwLength = 0;
    nRet = RegOpenKeyEx(HKEY_CURRENT_USER,
            "Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings",
            0, KEY_QUERY_VALUE, &hKey);
    if (nRet != ERROR_SUCCESS) {
        ERR("Failed to open registry from %s\n",
            "Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings");
        return;
    }
    //check auto proxy key exists
    lRet = RegQueryValueEx(hKey, "AutoConfigURL", 0, NULL, NULL, &dwLength);
    if (lRet != ERROR_SUCCESS && dwLength == 0) {
        ERR("Failed to query value from %s\n",
            "Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings\\AutoConfigURL");
    } else {
        //if exists
        url = (BYTE *)malloc(dwLength);
        if (url == NULL) {
            ERR("Failed to allocate a buffer\n");
        } else {
            memset(url, 0x00, dwLength);
            lRet = RegQueryValueEx(hKey, "AutoConfigURL", 0, NULL, url, &dwLength);
            if (lRet == ERROR_SUCCESS && dwLength != 0) {
                get_auto_proxy(url, http_proxy, https_proxy, ftp_proxy, socks_proxy);
                free(url);
                RegCloseKey(hKey);
                return;
            }
        }
        free(url);
    }
    //check manual proxy key exists
    lRet = RegQueryValueEx(hKey, "ProxyEnable", 0, NULL, NULL, &dwLength);
    if (lRet != ERROR_SUCCESS && dwLength == 0) {
        ERR("Failed to query value from %s\n",
            "Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings\\ProxyEnable");
        RegCloseKey(hKey);
        return;
    }
    proxyenable = (BYTE*)malloc(dwLength);
    if (proxyenable == NULL) {
        ERR("Failed to allocate a buffer\n");
        RegCloseKey(hKey);
        return;
    }

    lRet = RegQueryValueEx(hKey, "ProxyEnable", 0, NULL, proxyenable, &dwLength);
    if (lRet != ERROR_SUCCESS) {
        free(proxyenable);
        ERR("Failed to query value from %s\n",
            "Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings\\ProxyEnable");
        RegCloseKey(hKey);
        return;
    }
    if (*(char *)proxyenable == 0) {
        free(proxyenable);
        RegCloseKey(hKey);
        return;
    }

    dwLength = 0;
    lRet = RegQueryValueEx(hKey, "ProxyServer", 0, NULL, NULL, &dwLength);
    if (lRet != ERROR_SUCCESS && dwLength == 0) {
        ERR("Failed to query value from from %s\n",
                "Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings");
        RegCloseKey(hKey);
        return;
    }

    proxyserver = (BYTE*)malloc(dwLength);
    if (proxyserver == NULL) {
        ERR("Failed to allocate a buffer\n");
        RegCloseKey(hKey);
        return;
    }

    memset(proxyserver, 0x00, dwLength);
    lRet = RegQueryValueEx(hKey, "ProxyServer", 0, NULL, proxyserver, &dwLength);
    if (lRet != ERROR_SUCCESS) {
        free(proxyserver);
        ERR("Failed to query value from from %s\n",
            "Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings");
        RegCloseKey(hKey);
        return;
    }

    INFO("proxy value: %s\n", (char *)proxyserver);
    real_proxy = malloc(DEFAULTBUFLEN);
    if (real_proxy == NULL) {
        ERR("Failed to allocate a buffer\n");
        free(proxyserver);
        RegCloseKey(hKey);
        return;
    }

    for (p = strtok((char *)proxyserver, ";"); p; p = strtok(NULL, ";")) {
        if (strstr(p, HTTP_PROTOCOL)) {
            remove_string(p, real_proxy, HTTP_PROTOCOL);
            strcpy(http_proxy, real_proxy);
        } else if (strstr(p, HTTPS_PROTOCOL)) {
            remove_string(p, real_proxy, HTTPS_PROTOCOL);
            strcpy(https_proxy, real_proxy);
        } else if (strstr(p, FTP_PROTOCOL)) {
            remove_string(p, real_proxy, FTP_PROTOCOL);
            strcpy(ftp_proxy, real_proxy);
        } else if (strstr(p, SOCKS_PROTOCOL)) {
            remove_string(p, real_proxy, SOCKS_PROTOCOL);
            strcpy(socks_proxy, real_proxy);
        } else {
            INFO("all protocol uses the same proxy server: %s\n", p);
            strcpy(http_proxy, p);
            strcpy(https_proxy, p);
            strcpy(ftp_proxy, p);
            strcpy(socks_proxy, p);
        }
    }
    free(real_proxy);
    free(proxyserver);
    RegCloseKey(hKey);
}

bool make_sdcard_lock_os(char *sdcard)
{
    char *lock_file = g_strdup_printf("%s.lck", sdcard);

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
    char *lock_file = g_strdup_printf("%s.lck", sdcard);
    HANDLE hFile2;
    int ret = ERR_UNLCK;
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
        } else {
            return ret;
        }
    } else {
        ERR("lockfile exists but, it is not locked.\n");
        CloseHandle(hFile2);
    }
    return ret;
}
