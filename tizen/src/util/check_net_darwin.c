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
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <ifaddrs.h>
#include <SystemConfiguration/SystemConfiguration.h>

static CFDictionaryRef proxySettings;

static char *cfstring_to_cstring(CFStringRef str) {
    if (str == NULL) {
        return NULL;
    }

    CFIndex length = CFStringGetLength(str);
    CFIndex maxSize = CFStringGetMaximumSizeForEncoding(length, kCFStringEncodingUTF8);
    char *buffer = (char *)malloc(maxSize);
    if (CFStringGetCString(str, buffer, maxSize, kCFStringEncodingUTF8)) {
        return buffer;
    }
    return NULL;
}

static int cfnumber_to_int(CFNumberRef num) {
    if (!num) {
        return 0;
    }

    int value;
    CFNumberGetValue(num, kCFNumberIntType, &value);
    return value;
}


static int get_auto_proxy(void)
{
    char type[DEFAULTBUFLEN];
    char proxy[DEFAULTBUFLEN];
    char line[DEFAULTBUFLEN];
    FILE *fp_pacfile;
    char *p = NULL;

    CFStringRef pacURL = (CFStringRef)CFDictionaryGetValue(proxySettings,
            kSCPropNetProxiesProxyAutoConfigURLString);
    if (pacURL) {
        char url[DEFAULTBUFLEN] = {};
        CFStringGetCString(pacURL, url, sizeof url, kCFStringEncodingASCII);
        fprintf(stderr, "pac address: %s\n", (char*)url);
        download_url(url);
    }

    fp_pacfile = fopen(pac_tempfile, "r");
    if (fp_pacfile != NULL) {
        while (fgets(line, DEFAULTBUFLEN, fp_pacfile) != NULL) {
            if ((strstr(line, "return") != NULL) && (strstr(line, "if") == NULL)) {
                fprintf(stderr, "line found %s", line);
                sscanf(line, "%*[^\"]\"%s %s", type, proxy);
            }
        }

        if (g_str_has_prefix(type, DIRECT)) {
            fprintf(stdout, "MODE:Auto\n");
            fprintf(stdout, "http_proxy= http_proxy= ftp_proxy= socks_proxy=");
            fclose(fp_pacfile);
        } else if (g_str_has_prefix(type, PROXY)) {
            p = strtok(proxy, "\";");
            if (p != NULL) {
                fprintf(stdout, "MODE:Auto\n");
                fprintf(stdout, "http_proxy=%s http_proxy=%s ftp_proxy=%s socks_proxy=%s", p, p, p, p);
            }
            fclose(fp_pacfile);
        } else {
            fprintf(stderr, "pac file is not wrong! It could be the wrong pac address or pac file format\n");
            fclose(fp_pacfile);
        }
    } else {
        fprintf(stderr, "fail to get pacfile fp\n");
        fprintf(stdout, "MODE:None\n");
        return -1;
    }

    remove(pac_tempfile);
    return 0;
}

static void get_proxy(void)
{
    char *hostname;
    int port;
    CFNumberRef isEnable;
    CFStringRef proxyHostname;
    CFNumberRef proxyPort;
    CFDictionaryRef proxySettings;
    proxySettings = SCDynamicStoreCopyProxies(NULL);
    char http_proxy[DEFAULTBUFLEN] = {0,};
    char https_proxy[DEFAULTBUFLEN] = {0,};
    char ftp_proxy[DEFAULTBUFLEN] = {0,};
    char socks_proxy[DEFAULTBUFLEN] = {0,};

    isEnable = CFDictionaryGetValue(proxySettings, kSCPropNetProxiesHTTPEnable);
    if (cfnumber_to_int(isEnable)) {
        // Get proxy hostname
        proxyHostname = CFDictionaryGetValue(proxySettings, kSCPropNetProxiesHTTPProxy);
        hostname = cfstring_to_cstring(proxyHostname);
        // Get proxy port
        proxyPort = CFDictionaryGetValue(proxySettings, kSCPropNetProxiesHTTPPort);
        port = cfnumber_to_int(proxyPort);
        // Save hostname & port
        snprintf(http_proxy, DEFAULTBUFLEN, "%s:%d", hostname, port);

        free(hostname);
    }

    isEnable = CFDictionaryGetValue(proxySettings, kSCPropNetProxiesHTTPSEnable);
    if (cfnumber_to_int(isEnable)) {
        // Get proxy hostname
        proxyHostname = CFDictionaryGetValue(proxySettings, kSCPropNetProxiesHTTPSProxy);
        hostname = cfstring_to_cstring(proxyHostname);
        // Get proxy port
        proxyPort = CFDictionaryGetValue(proxySettings, kSCPropNetProxiesHTTPSPort);
        port = cfnumber_to_int(proxyPort);
        // Save hostname & port
        snprintf(https_proxy, DEFAULTBUFLEN, "%s:%d", hostname, port);

        free(hostname);
    }

    isEnable = CFDictionaryGetValue(proxySettings, kSCPropNetProxiesFTPEnable);
    if (cfnumber_to_int(isEnable)) {
        // Get proxy hostname
        proxyHostname = CFDictionaryGetValue(proxySettings, kSCPropNetProxiesFTPProxy);
        hostname = cfstring_to_cstring(proxyHostname);
        // Get proxy port
        proxyPort = CFDictionaryGetValue(proxySettings, kSCPropNetProxiesFTPPort);
        port = cfnumber_to_int(proxyPort);
        // Save hostname & port
        snprintf(ftp_proxy, DEFAULTBUFLEN, "%s:%d", hostname, port);

        free(hostname);
    }

    isEnable = CFDictionaryGetValue(proxySettings, kSCPropNetProxiesSOCKSEnable);
    if (cfnumber_to_int(isEnable)) {
        // Get proxy hostname
        proxyHostname = CFDictionaryGetValue(proxySettings, kSCPropNetProxiesSOCKSProxy);
        hostname = cfstring_to_cstring(proxyHostname);
        // Get proxy port
        proxyPort = CFDictionaryGetValue(proxySettings, kSCPropNetProxiesSOCKSPort);
        port = cfnumber_to_int(proxyPort);
        // Save hostname & port
        snprintf(socks_proxy, DEFAULTBUFLEN, "%s:%d", hostname, port);

        free(hostname);
    }

    fprintf(stdout, "http_proxy= %s https_proxy=%s ftp_proxy=%s socks_proxy=%s", http_proxy, https_proxy, ftp_proxy, socks_proxy);
    CFRelease(proxySettings);
}

void get_host_proxy_os(void)
{
    proxySettings = SCDynamicStoreCopyProxies(NULL);
    if (proxySettings) {
        if (get_auto_proxy() < 0) {
            fprintf(stdout, "MODE:Manual\n");
            get_proxy();
        }
    }
}

void get_host_interface_all_os(void)
{
    if (access(PATH_IFCONFIG, F_OK) != -1) {
        system("/sbin/ifconfig -a");
    } else {
        fprintf(stderr, "ifconfig does not exist!\n");
        exit(1);
    }
}

void get_host_bridge_os(void)
{
    if (access(PATH_IFCONFIG, F_OK) != -1) {
        system("/sbin/ifconfig bridge1");
    } else {
        fprintf(stderr, "ifconfig does not exist!\n");
        exit(1);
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

    exit(0);
}
