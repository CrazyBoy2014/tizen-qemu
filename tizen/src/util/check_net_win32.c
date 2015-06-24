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
#define _WIN32_WINNT 0x0601
#include <winsock2.h>
#include <iphlpapi.h>
#include "check_net.h"

#define ALL_INTERFACE 0
#define BRIDGE_ONLY 1
#define MALLOC(x) HeapAlloc(GetProcessHeap(), 0, (x))
#define FREE(x) HeapFree(GetProcessHeap(), 0, (x))
#define WORKING_BUFFER_SIZE 15000
#define MAX_TRIES 3

static const char *pactempfile = ".autoproxy";

static int get_auto_proxy(BYTE *url)
{
    char type[DEFAULTBUFLEN];
    char proxy[DEFAULTBUFLEN];
    char line[DEFAULTBUFLEN];
    FILE *fp_pacfile;
    char *p = NULL;

    fprintf(stdout, "MODE:Auto\n");
    fprintf(stdout, "pac address: %s\n", (char *)url);
    download_url((char *)url);

    fp_pacfile = fopen(pactempfile, "r");
    if (fp_pacfile != NULL) {
        while (fgets(line, DEFAULTBUFLEN, fp_pacfile) != NULL) {
            if ( (strstr(line, "return") != NULL) && (strstr(line, "if") == NULL)) {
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

    remove(pactempfile);

    return 0;
}

void get_host_proxy_os(void)
{
    HKEY hKey;
    int nRet;
    LONG lRet;
    BYTE *proxyenable, *proxyserver;
    char *p;
    BYTE *url = NULL;
    char http_proxy[DEFAULTBUFLEN] = {0,};
    char https_proxy[DEFAULTBUFLEN] = {0,};
    char ftp_proxy[DEFAULTBUFLEN] = {0,};
    char socks_proxy[DEFAULTBUFLEN] = {0,};

    DWORD dwLength = 0;
    nRet = RegOpenKeyEx(HKEY_CURRENT_USER,
            "Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings",
            0, KEY_QUERY_VALUE, &hKey);
    if (nRet != ERROR_SUCCESS) {
        fprintf(stderr, "Failed to open registry from %s\n",
            "Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings");
        return;
    }
    //check auto proxy key exists
    lRet = RegQueryValueEx(hKey, "AutoConfigURL", 0, NULL, NULL, &dwLength);
    if (lRet != ERROR_SUCCESS && dwLength == 0) {
        fprintf(stderr, "Failed to query value from %s\n",
            "Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings\\AutoConfigURL");
    } else {
        //if exists
        url = (BYTE *)malloc(dwLength);
        if (url == NULL) {
            fprintf(stderr, "Failed to allocate a buffer\n");
        } else {
            memset(url, 0x00, dwLength);
            lRet = RegQueryValueEx(hKey, "AutoConfigURL", 0, NULL, url, &dwLength);
            if (lRet == ERROR_SUCCESS && dwLength != 0) {
                get_auto_proxy(url);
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
        fprintf(stderr, "Failed to query value from %s\n",
            "Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings\\ProxyEnable");
        RegCloseKey(hKey);
        return;
    }
    proxyenable = (BYTE*)malloc(dwLength);
    if (proxyenable == NULL) {
        fprintf(stderr, "Failed to allocate a buffer\n");
        RegCloseKey(hKey);
        return;
    }

    lRet = RegQueryValueEx(hKey, "ProxyEnable", 0, NULL, proxyenable, &dwLength);
    if (lRet != ERROR_SUCCESS) {
        free(proxyenable);
        fprintf(stderr, "Failed to query value from %s\n",
            "Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings\\ProxyEnable");
        RegCloseKey(hKey);
        return;
    }
    if (*(char *)proxyenable == 0) {
        fprintf(stdout, "MODE:None\n");
        free(proxyenable);
        RegCloseKey(hKey);
        return;
    }

    dwLength = 0;
    lRet = RegQueryValueEx(hKey, "ProxyServer", 0, NULL, NULL, &dwLength);
    if (lRet != ERROR_SUCCESS && dwLength == 0) {
        fprintf(stderr, "Failed to query value from from %s\n",
                "Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings");
        RegCloseKey(hKey);
        return;
    }

    proxyserver = (BYTE*)malloc(dwLength);
    if (proxyserver == NULL) {
        fprintf(stderr, "Failed to allocate a buffer\n");
        RegCloseKey(hKey);
        return;
    }

    memset(proxyserver, 0x00, dwLength);
    lRet = RegQueryValueEx(hKey, "ProxyServer", 0, NULL, proxyserver, &dwLength);
    if (lRet != ERROR_SUCCESS) {
        free(proxyserver);
        fprintf(stderr, "Failed to query value from from %s\n",
            "Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings");
        RegCloseKey(hKey);
        return;
    }

    //fprintf(stdout, "proxy value: %s\n", (char *)proxyserver);

    fprintf(stdout, "MODE:Manual\n");
    for (p = strtok((char *)proxyserver, ";"); p; p = strtok(NULL, ";")) {
        if (strstr(p, HTTP_PROTOCOL)) {
            remove_string(p, http_proxy, HTTP_PROTOCOL);
        } else if (strstr(p, HTTPS_PROTOCOL)) {
            remove_string(p, https_proxy, HTTPS_PROTOCOL);
        } else if (strstr(p, FTP_PROTOCOL)) {
            remove_string(p, ftp_proxy, FTP_PROTOCOL);
        } else if (strstr(p, SOCKS_PROTOCOL)) {
            remove_string(p, socks_proxy, SOCKS_PROTOCOL);
        } else {
            fprintf(stdout, "http_proxy=%s https_proxy=%s ftp_proxy=%s socks_proxy=%s", p, p, p, p);
            free(p);
            free(proxyserver);
            RegCloseKey(hKey);
            return;
        }
    }
    free(p);
    fprintf(stdout, "http_proxy=%s https_proxy=%s ftp_proxy=%s socks_proxy=%s", http_proxy, https_proxy, ftp_proxy, socks_proxy);
    free(proxyserver);
    RegCloseKey(hKey);
}

static print_interface(PIP_ADAPTER_INFO pAdapter, PIP_ADAPTER_ADDRESSES pAddresses)
{
    int i;
    IP_ADAPTER_DNS_SERVER_ADDRESS *pDnServer = NULL;
    struct sockaddr_in *pAddr;

    fprintf(stdout, "Adapter Desc: %s\n", pAdapter->Description);
    fprintf(stdout, "Index: %d\n", pAdapter->Index);
    fprintf(stdout, "ClassID: %s\n", pAdapter->AdapterName);
    /*
       typedef enum  {
       IfOperStatusUp = 1,
       IfOperStatusDown,
       IfOperStatusTesting,
       IfOperStatusUnknown,
       IfOperStatusDormant,
       IfOperStatusNotPresent,
       IfOperStatusLowerLayerDown
       } IF_OPER_STATUS;
     */
    fprintf(stdout, "Operating Status: %d\n", pAddresses->OperStatus);
    fprintf(stdout, "Ethernet Address: ");
    for (i = 0; i < pAdapter->AddressLength; i++) {
        if (i == (pAdapter->AddressLength - 1))
            fprintf(stdout, "%.2X\n", (int) pAdapter->Address[i]);
        else
            fprintf(stdout, "%.2X-", (int) pAdapter->Address[i]);
    }
    if (pAdapter->DhcpEnabled) {
        fprintf(stdout, "Use DHCP Server: Yes\n");
        //      fprintf(stdout, "DHCP Server Address: %s\n", pAdapter->DhcpServer.IpAddress.String);
    } else {
        fprintf(stdout, "Use DHCP Server: No\n");
        fprintf(stdout, "IP Address: %s\n", pAdapter->IpAddressList.IpAddress.String);
        fprintf(stdout, "IP Mask: %s\n", pAdapter->IpAddressList.IpMask.String);
        fprintf(stdout, "Gateway: %s\n", pAdapter->GatewayList.IpAddress.String);

    }

    pDnServer = pAddresses->FirstDnsServerAddress;
    if (pDnServer) {
        pAddr = (struct sockaddr_in*)pDnServer->Address.lpSockaddr;
        fprintf(stdout, "DNS server address: %s\n", inet_ntoa(pAddr->sin_addr));
    } else {
        fprintf(stdout, "DNS server address: No\n");
    }
    //  fprintf(stdout, "Friendly name: %wS\n", pAddresses->FriendlyName);
    fprintf(stdout, "\n");
}

static int get_host_interface(int value)
{
    PIP_ADAPTER_ADDRESSES pAddresses = NULL;
    PIP_ADAPTER_ADDRESSES pCurrAddresses = NULL;
    DWORD dwRetAddressVal = 0;
    ULONG flags = 0;

    PIP_ADAPTER_INFO pAdapterInfo;
    PIP_ADAPTER_INFO pCurrAdapter = NULL;
    DWORD dwRetVal = 0;
    UINT i;
    ULONG Iterations = 0;

    ULONG outBufLen = 0;
    outBufLen = WORKING_BUFFER_SIZE;

    do {

        pAddresses = (IP_ADAPTER_ADDRESSES *) MALLOC(outBufLen);
        if (pAddresses == NULL) {
            fprintf(stderr, "Memory allocation failed for IP_ADAPTER_ADDRESSES struct\n");
            return 1;
        }

        dwRetAddressVal = GetAdaptersAddresses(AF_INET, flags, NULL, pAddresses, &outBufLen);

        if (dwRetAddressVal == ERROR_BUFFER_OVERFLOW) {
            FREE(pAddresses);
            pAddresses = NULL;
        } else {
            break;
        }

        Iterations++;

    } while ((dwRetAddressVal == ERROR_BUFFER_OVERFLOW) && (Iterations < MAX_TRIES));


    ULONG ulOutBufLen = sizeof (IP_ADAPTER_INFO);
    pAdapterInfo = (IP_ADAPTER_INFO *) MALLOC(sizeof (IP_ADAPTER_INFO));
    if (pAdapterInfo == NULL) {
        fprintf(stderr, "Error allocating memory needed to call GetAdaptersinfo\n");
        return 1;
    }
    if (GetAdaptersInfo(pAdapterInfo, &ulOutBufLen) == ERROR_BUFFER_OVERFLOW) {
        FREE(pAdapterInfo);
        pAdapterInfo = (IP_ADAPTER_INFO *) MALLOC(ulOutBufLen);
        if (pAdapterInfo == NULL) {
            fprintf(stderr, "Error allocating memory needed to call GetAdaptersinfo\n");
            return 1;
        }
    }
    dwRetVal = GetAdaptersInfo(pAdapterInfo, &ulOutBufLen);
    if (dwRetVal == NO_ERROR && dwRetAddressVal == NO_ERROR) {
        pCurrAdapter = pAdapterInfo;
        pCurrAddresses = pAddresses;
        while (pCurrAdapter && pCurrAddresses) {
            if (pCurrAdapter->Type == MIB_IF_TYPE_ETHERNET) {
                if (value == ALL_INTERFACE) {
                    print_interface(pCurrAdapter, pCurrAddresses);
                } else if (value == BRIDGE_ONLY) {
                    if (strcmp(pCurrAdapter->Description, "MAC Bridge Miniport") == 0 || strcmp(pCurrAdapter->Description, "Microsoft Network Adapter Multiplexor Driver") == 0) {
                        print_interface(pCurrAdapter, pCurrAddresses);
                        break;
                    }
                }
            }
            pCurrAdapter = pCurrAdapter->Next;
            pCurrAddresses = pCurrAddresses->Next;
        }
    } else {
        fprintf(stderr, "GetAdaptersInfo failed with error: %d\n", dwRetVal);
        return 1;
    }
    if (pAdapterInfo)
        FREE(pAdapterInfo);
    return 0;
}

int get_host_interface_all_os(void)
{
    return get_host_interface(ALL_INTERFACE);
}

int get_host_bridge_os(void)
{
    return get_host_interface(BRIDGE_ONLY);
}

void get_host_ip_os(void)
{
    fprintf(stderr, "not supported now\n");
}
