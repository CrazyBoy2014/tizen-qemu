/*
 * Net helper
 *
 * Copyright (c) 2014 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  MunKyu Im       <munkyu.im@samsung.com>
 *  Jinhyung Choi   <jinh0.choi@samsung.com>
 *  SeokYeon Hwnag  <syeon.hwang@samsung.com>
 *  Sangho Park     <sangho.p@samsung.com>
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

#ifndef SDB_SERVER_H_
#define SDB_SERVER_H_

#include <errno.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef _WIN32
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#else /* !_WIN32 */
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <netdb.h>
#endif /* !_WIN32 */


#define SDB_HOST_PORT 26099

#define START_VM_BASE_PORT 26100
#define END_VM_BASE_PORT 26200

#define SDB_TCP_INDEX 1
#define GDB_TCP_INDEX 2
#define ECS_TCP_INDEX 3
#define SPICE_TCP_INDEX 3
#define SDB_UDP_NOTI_PORT_INDEX 3

#define SDB_GUEST_PORT  (START_VM_BASE_PORT + SDB_TCP_INDEX)
#define GDB_GUEST_PORT  (START_VM_BASE_PORT + GDB_TCP_INDEX)
#ifdef __cplusplus
extern "C" {
#endif
void init_sdb_and_vm_base_port(void);
int inet_strtoip(const char*  str, uint32_t  *ip);
int socket_send(int fd, const void*  buf, int  buflen);
int check_port_bind_listen(uint32_t port);
bool is_sdb_daemon_initialized(void);

extern int emul_vm_base_socket;

#define STATE_RUNNING 0
#define STATE_SUSPEND 1
void notify_all_sdb_clients(int state);
#ifdef __cplusplus
}
#endif
#endif

