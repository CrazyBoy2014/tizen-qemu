#ifndef SDB_SERVER_H_
#define SDB_SERVER_H_

#include <errno.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef _WIN32
#include <winsock2.h>
#include <windows.h>
#include <ws2tcpip.h>

#ifdef JOB_STATUS_PAUSED
#undef JOB_STATUS_PAUSED
#endif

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

void init_sdb_and_vm_base_port(void);
int inet_strtoip(const char*  str, uint32_t  *ip);
int socket_send(int fd, const void*  buf, int  buflen);
int check_port_bind_listen(uint32_t port);
bool is_sdb_daemon_initialized(void);

extern int emul_vm_base_socket;

#define STATE_RUNNING 0
#define STATE_SUSPEND 1
void notify_all_sdb_clients(int state);

#endif

