/*
 * Check Network status
 *
 * Copyright (c) 2014 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 * MunKyu Im <munkyu.im@samsung.com>
 * Sangho Park <sangho1206.park@samsung.com>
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
 * MA  02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

#ifndef __CHECK_NET_H__
#define __CHECK_NET_H__

#include <string.h>
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <glib/gprintf.h>

#define HTTP_PROTOCOL "http="
#define HTTP_PREFIX "http://"
#define HTTPS_PROTOCOL "https="
#define FTP_PROTOCOL "ftp="
#define SOCKS_PROTOCOL "socks="
#define DIRECT "DIRECT"
#define PROXY "PROXY"
#define MAXPORTLEN 6
#define DEFAULTBUFLEN 512

#define GNOME_PROXY_MODE 0
#define GNOME_PROXY_AUTOCONFIG_URL 1
#define GNOME_PROXY_HTTP_HOST 2
#define GNOME_PROXY_HTTP_PORT 3
#define GNOME_PROXY_HTTPS_HOST 4
#define GNOME_PROXY_HTTPS_PORT 5
#define GNOME_PROXY_FTP_HOST 6
#define GNOME_PROXY_FTP_PORT 7
#define GNOME_PROXY_SOCKS_HOST 8
#define GNOME_PROXY_SOCKS_PORT 9
#define GCONFTOOL 0
#define GSETTINGS 1

#define ARG_PROXY   "--proxy"
#define ARG_INTERFACE_ALL   "--interface-all"
#define ARG_BRIDGE   "--bridge"
#define ARG_HOST_IP   "--host-ip"
#define PATH_IFCONFIG "/sbin/ifconfig"

extern const char *pac_tempfile;

void get_host_proxy_os(void);
void get_host_interface_all_os(void);
void get_host_bridge_os(void);

void download_url(char *);
size_t write_data(void *, size_t, size_t, FILE *);
void remove_string(char *, char *, const char *);
void get_host_ip_os(void);

#endif

