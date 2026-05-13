/*
 * Emulator Extra Package Installation Utility
 *
 * Copyright (c) 2014 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  Jinhyung choi   <jinhyung2.choi@samsung.com>
 *  Sangho Park     <sangho1206.park@samsung.com>
 *  YeongKyoon Lee  <yeongkyoon.lee@samsung.com>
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

#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <dirent.h>

#include "qemu/osdep.h"
#include "qemu/queue.h"

#include "hw/virtio/maru_virtio_evdi.h"

#include "extra_pkgs_install.h"
#include "emul_state.h"
#include "debug_ch.h"

MULTI_DEBUG_CHANNEL(qemu, pkgs);

/* FIXME: getting add-on path */
static char *get_addon_path(void)
{
#ifndef CONFIG_WIN32
    const char *parent = "../../../";
    const char *separator = "/";
#else
    const char *parent = "..\\..\\..\\";
    const char *separator = "\\";
#endif

    int ret = 0;

    const char *profile_name = get_profile_name();
    if (!profile_name) {
        return NULL;
    }

    char *extra_path = (char *)malloc(MAX_PKG_LIST);
    if (!extra_path) {
        LOG_SEVERE("cannot alloc extra_path.\n");
        return NULL;
    }

    ret = snprintf(extra_path, (size_t)MAX_PKG_LIST, "%s%s%s%s%s%s%s",
            get_bin_path(), parent, profile_name, separator,
            IMAGE_DIRECTORY, separator, ADDON_DIRECTORY);
    if (ret < 0) {
        LOG_SEVERE("ADDON PATH composition is failed.\n");
    }

    LOG_INFO("ADDON PATH: %s\n", extra_path);

    return extra_path;
}

static void add_addon_pkgs_name(char *pkgs, char *name)
{
    int len = strlen(pkgs);
    if (len == 0) {
        strncpy(pkgs, name, MAX_PKG_LIST-1);
    } else {
        char pkg[MAX_PKG_LIST];
        snprintf(pkg, MAX_PKG_LIST, ", %s", name);
        strncat(pkgs,pkg,MAX_PKG_LIST-len-1);
    }
}

static void send_to_emuld(char *addon, char *pkgs)
{
    int ret = 0;
    int data_len = 0;
    int action = 1;
    char data[MAX_PKG_LIST + MAX_PATH_PKG_LIST + 1];

    memset(data, 0, sizeof(data));
    snprintf(data, sizeof(data), "%s, %s", addon, pkgs);

    data_len = strlen(data) + 1;
    int sndlen = 14 + data_len;
    char *sndbuf = (char *) g_malloc0(sndlen);
    if (!sndbuf) {
        LOG_SEVERE("Failed to alloc emuld message\n");
        return;
    }

    memcpy(sndbuf, CMD_PKG, 7);
    memcpy(sndbuf + 10, &data_len, 2);
    memcpy(sndbuf + 13, &action, 1);
    memcpy(sndbuf + 14, data, data_len);

    LOG_TRACE("sndbuf data: %s\n", sndbuf + 14);

    ret = send_to_evdi(route_ij, sndbuf, sndlen);
    (void)ret; /* Suppress unused variable warning */
    LOG_TRACE("send_to_evdi return value: %d\n", ret);
}

#ifdef CONFIG_WIN32
static char *strcasestr(const char *haystack, const char *needle)
{
    size_t length_needle;
    size_t length_haystack;
    size_t i;

    if (!haystack || !needle) {
        return NULL;
    }

    length_needle = strnlen(needle, MAX_PKG_LIST);
    length_haystack = strnlen(haystack, MAX_PKG_LIST);

    for (i = 0; i < length_haystack; i++) {
        size_t j;
        for (j = 0; j < length_needle; j++) {
            unsigned char c1;
            unsigned char c2;

            c1 = haystack[i+j];
            c2 = needle[j];
            if (toupper(c1) != toupper(c2)) {
                goto next;
            }
        }
        return (char *) haystack + i;
    next:
        ;
    }

    return NULL;
}
#endif /* CONFIG_WIN32 */

void epi_init(void)
{
    int pkg_count = 0;
    char sub_addon_path[512];
    DIR *main_dir = NULL;
    DIR *sub_dir = NULL;
    struct dirent *dir_entry = NULL;
    struct dirent *sub_dir_entry = NULL;
    char addon[MAX_PATH_PKG_LIST];
    char pkgs[MAX_PKG_LIST];
    char pkg_list[MAX_PKG_LIST];
    char *ext;
    char *addon_path = get_addon_path();

    if (!addon_path) {
        return;
    }

    main_dir = opendir(addon_path);
    if (!main_dir) {
        LOG_INFO("Add-on Directory is empty. No package install is required.\n");
        return;
    }

    memset(pkg_list, 0, sizeof(pkg_list));

    while ((dir_entry = readdir(main_dir))) {
        if ((strncasecmp(dir_entry->d_name, ".", 1) != 0) &&
            (strncasecmp(dir_entry->d_name, "..", 2) != 0)) {
            LOG_TRACE("reading addon directory: %s\n", dir_entry->d_name);

            memset(sub_addon_path, 0, 512);
            memset(addon, 0, sizeof(addon));
            memset(pkgs, 0, sizeof(pkgs));

            strncpy(addon, dir_entry->d_name, sizeof(addon));

#ifndef CONFIG_WIN32
            snprintf(sub_addon_path, sizeof(sub_addon_path), "%s/%s", addon_path, dir_entry->d_name);
#else
            snprintf(sub_addon_path, sizeof(sub_addon_path), "%s\\%s", addon_path, dir_entry->d_name);
#endif
            sub_dir = opendir(sub_addon_path);
            if (!sub_dir) {
                LOG_SEVERE("Add-on sub Directory open failed.");
                continue;
            }
            while ((sub_dir_entry = readdir(sub_dir))) {
                if ((strncasecmp(sub_dir_entry->d_name, ".", 1) != 0) &&
                    (strncasecmp(sub_dir_entry->d_name, "..", 2) != 0)) {
                    if (strlen(sub_dir_entry->d_name) <= 4) {
                        continue;
                    }

                    ext = &sub_dir_entry->d_name[strlen(sub_dir_entry->d_name) - 4];
                    if (strcmp(EXT_RPM, ext)) {
                        continue;
                    }
                    char* checkDup = strcasestr(pkg_list, sub_dir_entry->d_name);
                    if (checkDup != NULL) {
                        if (checkDup == pkg_list) {
                            LOG_INFO("duplicated package : %s\n", sub_dir_entry->d_name);
                            continue;
                        }
                        checkDup--;
                        if (*checkDup == ' ') {
                            LOG_INFO("duplicated package: %s\n", sub_dir_entry->d_name);
                            continue;
                        }
                    }

                    pkg_count++;
                    add_addon_pkgs_name(pkgs, sub_dir_entry->d_name);
                    add_addon_pkgs_name(pkg_list, sub_dir_entry->d_name);
                    LOG_TRACE("reading addon sub directory: %s\n", sub_dir_entry->d_name);
                }
            }

            LOG_INFO("pkgs: %s, %s\n", addon, pkgs);

            if (pkg_count == 0) {
                LOG_INFO("pkgs addon %s is empty. skip!\n", addon);
            } else {
                /* send to emuld */
                send_to_emuld(addon, pkgs);
            }

            closedir(sub_dir);
            pkg_count = 0;
        }
    }

    closedir(main_dir);
    free(addon_path);

    LOG_INFO("pkg_list: %s\n", pkg_list);
}