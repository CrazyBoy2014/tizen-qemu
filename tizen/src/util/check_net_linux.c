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

#include "check_net.h"
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <ifaddrs.h>

static int gproxytool = GSETTINGS;
static const char* gproxycmds[][2] = {
    { "gconftool-2 -g /system/proxy/mode" , "gsettings get org.gnome.system.proxy mode" },
    { "gconftool-2 -g /system/proxy/autoconfig_url", "gsettings get org.gnome.system.proxy autoconfig-url" },
    { "gconftool-2 -g /system/http_proxy/host", "gsettings get org.gnome.system.proxy.http host" },
    { "gconftool-2 -g /system/http_proxy/port", "gsettings get org.gnome.system.proxy.http port"},
    { "gconftool-2 -g /system/proxy/secure_host", "gsettings get org.gnome.system.proxy.https host" },
    { "gconftool-2 -g /system/proxy/secure_port", "gsettings get org.gnome.system.proxy.https port" },
    { "gconftool-2 -g /system/proxy/ftp_host", "gsettings get org.gnome.system.proxy.ftp host" },
    { "gconftool-2 -g /system/proxy/ftp_port", "gsettings get org.gnome.system.proxy.ftp port" },
    { "gconftool-2 -g /system/proxy/socks_host", "gsettings get org.gnome.system.proxy.socks host" },
    { "gconftool-2 -g /system/proxy/socks_port", "gsettings get org.gnome.system.proxy.socks port" },
};

static void process_string(char *buf)
{
    char tmp_buf[DEFAULTBUFLEN];

    /* remove single quotes of strings gotten by gsettings */
    if (gproxytool == GSETTINGS) {
        remove_string(buf, tmp_buf, "\'");
        memset(buf, 0, DEFAULTBUFLEN);
        strncpy(buf, tmp_buf, strlen(tmp_buf)-1);
    }
}

static int get_auto_proxy(void)
{
    char type[DEFAULTBUFLEN];
    char proxy[DEFAULTBUFLEN];
    char line[DEFAULTBUFLEN];
    FILE *fp_pacfile;
    char *p = NULL;
    FILE *output;
    char buf[DEFAULTBUFLEN];

    output = popen(gproxycmds[GNOME_PROXY_AUTOCONFIG_URL][gproxytool], "r");
    if (fscanf(output, "%s", buf) > 0) {
        process_string(buf);
        fprintf(stdout, "pac address: %s\n", buf);
        download_url(buf);
    }

    pclose(output);
    fp_pacfile = fopen(pac_tempfile, "r");
    if (fp_pacfile != NULL) {
        while (fgets(line, DEFAULTBUFLEN, fp_pacfile) != NULL) {
            if ((strstr(line, "return") != NULL) && (strstr(line, "if") == NULL)) {
                fprintf(stderr, "line found %s", line);
                sscanf(line, "%*[^\"]\"%s %s", type, proxy);
            }
        }

        if (g_str_has_prefix(type, DIRECT)) {
            fprintf(stdout, "Proxy addresses are not in use. Host OS uses direct connection.");
            fclose(fp_pacfile);
        } else if (g_str_has_prefix(type, PROXY)) {
            fprintf(stderr, "auto proxy is set to proxy mode\n");
            fprintf(stderr, "type: %s, proxy: %s\n", type, proxy);

            p = strtok(proxy, "\";");
            if (p != NULL) {
                fprintf(stdout, "http_proxy=%s https_proxy=%s ftp_proxy=%s socks_proxy=%s", p, p, p, p);
            }
            fclose(fp_pacfile);
        } else {
            fprintf(stderr, "pac file is not wrong! It could be the wrong pac address or pac file format\n");
            fclose(fp_pacfile);
        }
    } else {
        fprintf(stderr, "fail to get pacfile fp\n");
        return -1;
    }

    if (remove(pac_tempfile) < 0) {
        fprintf(stderr, "fail to remove the temporary pacfile\n");
    }

    return 0;
}

static void get_proxy(void)
{
    char buf[DEFAULTBUFLEN] = {0,};
    char buf_port[MAXPORTLEN] = {0,};
    char buf_proxy[DEFAULTBUFLEN] = {0,};
    char *buf_proxy_bak;
    char http_proxy[DEFAULTBUFLEN] = {0,};
    char https_proxy[DEFAULTBUFLEN] = {0,};
    char ftp_proxy[DEFAULTBUFLEN] = {0,};
    char socks_proxy[DEFAULTBUFLEN] = {0,};
    char *proxy;
    FILE *output;
    int MAXPROXYLEN = DEFAULTBUFLEN + MAXPORTLEN;

    output = popen(gproxycmds[GNOME_PROXY_HTTP_HOST][gproxytool], "r");
    if (fscanf(output, "%s", buf) > 0) {
        process_string(buf);
        snprintf(buf_proxy, DEFAULTBUFLEN, "%s", buf);
    }
    pclose(output);

    output = popen(gproxycmds[GNOME_PROXY_HTTP_PORT][gproxytool], "r");
    if (fscanf(output, "%s", buf_port) <= 0) {
        //for abnormal case: if can't find the key of http port, get from environment value.
        buf_proxy_bak = getenv("http_proxy");
        fprintf(stderr, "http_proxy from env: %s\n", buf_proxy_bak);
        if (buf_proxy_bak != NULL) {
            proxy = malloc(DEFAULTBUFLEN);
            remove_string(buf_proxy_bak, proxy, HTTP_PREFIX);
            strncpy(http_proxy, proxy, strlen(proxy)-1);
            free(proxy);
        }
        else {
            fprintf(stderr, "http_proxy is not set on env.\n");
            pclose(output);
            return;
        }

    }
    else {
        snprintf(http_proxy, MAXPROXYLEN, "%s:%s", buf_proxy, buf_port);
        memset(buf_proxy, 0, DEFAULTBUFLEN);
    }
    pclose(output);

    memset(buf, 0, DEFAULTBUFLEN);

    output = popen(gproxycmds[GNOME_PROXY_HTTPS_HOST][gproxytool], "r");
    if (fscanf(output, "%s", buf) > 0) {
        process_string(buf);
        snprintf(buf_proxy, DEFAULTBUFLEN, "%s", buf);
    }
    pclose(output);

    output = popen(gproxycmds[GNOME_PROXY_HTTPS_PORT][gproxytool], "r");
    if(fscanf(output, "%s", buf) > 0) {
        snprintf(https_proxy, MAXPROXYLEN, "%s:%s", buf_proxy, buf);
    }
    pclose(output);
    memset(buf, 0, DEFAULTBUFLEN);
    memset(buf_proxy, 0, DEFAULTBUFLEN);

    output = popen(gproxycmds[GNOME_PROXY_FTP_HOST][gproxytool], "r");
    if (fscanf(output, "%s", buf) > 0) {
        process_string(buf);
        snprintf(buf_proxy, DEFAULTBUFLEN, "%s", buf);
    }
    pclose(output);

    output = popen(gproxycmds[GNOME_PROXY_FTP_PORT][gproxytool], "r");
    if (fscanf(output, "%s", buf) > 0) {
        snprintf(ftp_proxy, MAXPROXYLEN, "%s:%s", buf_proxy, buf);
    }
    pclose(output);
    memset(buf, 0, DEFAULTBUFLEN);
    memset(buf_proxy, 0, DEFAULTBUFLEN);

    output = popen(gproxycmds[GNOME_PROXY_SOCKS_HOST][gproxytool], "r");
    if (fscanf(output, "%s", buf) > 0) {
        process_string(buf);
        snprintf(buf_proxy, DEFAULTBUFLEN, "%s", buf);
    }
    pclose(output);

    output = popen(gproxycmds[GNOME_PROXY_SOCKS_PORT][gproxytool], "r");
    if (fscanf(output, "%s", buf) > 0) {
        snprintf(socks_proxy, MAXPROXYLEN, "%s:%s", buf_proxy, buf);
    }

    fprintf(stdout, "http_proxy=%s https_proxy=%s ftp_proxy=%s socks_proxy=%s", http_proxy, https_proxy, ftp_proxy, socks_proxy);
    pclose(output);
}


void get_host_proxy_os(void)
{
    char buf[DEFAULTBUFLEN];
    FILE *output;
    int ret;

    output = popen(gproxycmds[GNOME_PROXY_MODE][gproxytool], "r");
    ret = fscanf(output, "%s", buf);
    if (ret <= 0) {
        pclose(output);
        fprintf(stderr, "Try to use gsettings to get proxy\n");
        gproxytool = GSETTINGS;
        output = popen(gproxycmds[GNOME_PROXY_MODE][gproxytool], "r");
        ret = fscanf(output, "%s", buf);
    }
    if (ret > 0) {
        process_string(buf);
        //priority : auto > manual > none
        if (strcmp(buf, "auto") == 0) {
            fprintf(stdout, "MODE:Auto\n");
            get_auto_proxy();
        } else if (strcmp(buf, "manual") == 0) {
            fprintf(stdout, "MODE:Manual\n");
            get_proxy();
        } else if (strcmp(buf, "none") == 0) {
            fprintf(stdout, "MODE:None\n");
        }
    }
    pclose(output);
}

int get_host_interface_all_os(void)
{
    if (access(PATH_IFCONFIG, F_OK) != -1) {
        system("/sbin/ifconfig -a");
        return 0;
    } else {
        fprintf(stderr, "ifconfig does not exist!\n");
        return 1;
    }
}

int get_host_bridge_os(void)
{
    if (access(PATH_IFCONFIG, F_OK) != -1) {
        system("/sbin/ifconfig bridge1");
        return 0;
    } else {
        fprintf(stderr, "ifconfig does not exist!\n");
        return 1;
    }
}

void get_host_ip_os(void)
{
    struct ifaddrs *ifap, *ifa;
    struct sockaddr_in *sa;
    char *addr;

    getifaddrs(&ifap);
    for (ifa = ifap; ifa; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr->sa_family == AF_INET) {
            sa = (struct sockaddr_in *) ifa->ifa_addr;
            addr = inet_ntoa(sa->sin_addr);
            fprintf(stdout, "Interface:%s Address:%s\n", ifa->ifa_name, addr);
        }
    }

    freeifaddrs(ifap);
}
