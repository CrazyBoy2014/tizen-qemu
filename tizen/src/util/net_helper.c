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

#include "emulator.h"
#include "emul_state.h"
#include "net_helper.h"
#include "qemu/sockets.h"
#include "net/slirp.h"
#include "block/nbd.h"
#include "qemu/error-report.h"


#include "hw/virtio/maru_virtio_input.h"
#include "hw/maru_pm.h"
#include "ecs/ecs.h"
#include "ecs/ecs_internal.h"
#include "new_debug_ch.h"
#include "sysemu/runstate.h"

#ifdef _WIN32
//#include <ws2tcpip.h>
#else /* !_WIN32 */
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <netdb.h>
#endif /* !_WIN32 */

DECLARE_DEBUG_CHANNEL(net_helper);

#define BUF_SIZE 64
#define MAX_TRIAL 20
#define MAX_USER_NAME_LEN 36

int emul_vm_base_socket;
static bool sdb_daemon_is_initialized = false;
static QemuThread thread_id;

int inet_strtoip(const char*  str, uint32_t  *ip)
{
    int  comp[4];

    if (sscanf(str, "%d.%d.%d.%d", &comp[0], &comp[1], &comp[2], &comp[3]) != 4)
        return -1;

    if ((unsigned)comp[0] >= 256 ||
            (unsigned)comp[1] >= 256 ||
            (unsigned)comp[2] >= 256 ||
            (unsigned)comp[3] >= 256)
        return -1;

    *ip = (uint32_t)((comp[0] << 24) | (comp[1] << 16) |
            (comp[2] << 8)  |  comp[3]);
    return 0;
}

int check_port_bind_listen(uint32_t port)
{
    struct sockaddr_in addr;
    int ret = -1;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    ret = qemu_socket(PF_INET, SOCK_STREAM, 0);
    if (ret < 0) {
        LOG_SEVERE("socket creation failed.\n");
        return -1;
    }

    qemu_set_nonblock(ret);

    if (socket_set_fast_reuse(ret) != 0) {
        LOG_SEVERE("It cannot be reach here.\n");
        closesocket(ret);
        return -1;
    }

    if (bind(ret, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        LOG_INFO("bind failed for port: %d, errno: %d\n", port, errno);
        closesocket(ret);
        return -1;
    }

    if (listen(ret, 1) != 0) {
        LOG_SEVERE("listen failed :%s-%d\n", strerror(errno), errno);
        closesocket(ret);
        return -1;
    }

    return ret;
}

static int prepare_network_port(uint32_t base_port)
{
    int ret = -1;

    /* no need to redir if network is tap */
#ifdef CONFIG_SLIRP    
    if (!is_netclient_tap_attached()) {
        if (!hostfwd_try_add(0, NULL, base_port + SDB_TCP_INDEX,
                NULL, SDB_GUEST_PORT)) {
            LOG_INFO("TCP port %"PRIu32" is aleady occupied",
                    base_port + SDB_TCP_INDEX);

            return -1;
        }

        if (!hostfwd_try_add(0, NULL, base_port + GDB_TCP_INDEX,
                NULL, GDB_GUEST_PORT)) {
            LOG_INFO("TCP port %"PRIu32" is aleady occupied",
                    base_port + GDB_TCP_INDEX);
            hostfwd_try_remove(0, NULL, base_port + SDB_TCP_INDEX);

            return -1;
        }
    }
#endif //CONFIG_SLIRP
    if ((ret = check_port_bind_listen(base_port + ECS_TCP_INDEX)) < 0) {
        LOG_INFO("TCP port %"PRIu32" is aleady occupied",
                base_port + ECS_TCP_INDEX);
#ifdef CONFIG_SLIRP 
        if (!is_netclient_tap_attached()) {
            hostfwd_try_remove(0, NULL, base_port + SDB_TCP_INDEX);
            hostfwd_try_remove(0, NULL, base_port + GDB_TCP_INDEX);
        }
#endif //CONFIG_SLIRP
        return -1;
    }

    g_assert(ret >= 0);

    // save ecs socket fd as global variable
    // FIXME: should not use global variable.
    emul_vm_base_socket = ret;

    return ret;
}

static void start_sdb_noti_server(int server_port);

void init_sdb_and_vm_base_port(void)
{
    uint32_t port = -1;

    for (port = START_VM_BASE_PORT ; port < END_VM_BASE_PORT; port += 10) {
        if (prepare_network_port(port) < 0) {
            continue;
        }

        break;
    }

    if (port >= END_VM_BASE_PORT) {
        error_report("It seems too many emulator instances are "
                "running on this machine. Aborting.");
        exit(1);
    }

    LOG_INFO("Emulator base port is %"PRIu32".\n", port);

    start_sdb_noti_server(port + SDB_UDP_NOTI_PORT_INDEX);

    vm_base_port = port;
}

/*
 * SDB Notification server
 */

#define RECV_BUF_SIZE 32
typedef struct SDB_Noti_Server {
    int server_fd;
    GIOChannel *server_chan;
    guint server_tag;
} SDB_Noti_Server;

typedef struct SDB_Client {
    int port;
    struct sockaddr_in addr;
    char serial[RECV_BUF_SIZE];

    QTAILQ_ENTRY(SDB_Client) next;
} SDB_Client;

static QTAILQ_HEAD(SDB_ClientHead, SDB_Client)
clients = QTAILQ_HEAD_INITIALIZER(clients);

static SDB_Noti_Server *current_server;
static QemuMutex mutex_clients;
static QemuMutex mutex_request;

static void remove_sdb_client(SDB_Client* client)
{
    if (client == NULL) {
        return;
    }

    qemu_mutex_lock(&mutex_clients);

    QTAILQ_REMOVE(&clients, client, next);

    qemu_mutex_unlock(&mutex_clients);

    g_free(client);
}

static void send_to_sdb_client(SDB_Client* client, int state)
{
    struct sockaddr_in sock_addr;
    int s, slen = sizeof(sock_addr);
    int serial_len = 0;
    char buf[BUF_SIZE];

    if ((s = qemu_socket(AF_INET, SOCK_STREAM, 0)) == -1){
          LOG_INFO("socket creation error! %d\n", errno);
          return;
    }

    memset(&sock_addr, 0, sizeof(sock_addr));

    sock_addr.sin_family = AF_INET;
    sock_addr.sin_port = htons(client->port);
    sock_addr.sin_addr = (client->addr).sin_addr;

    if (connect(s, (struct sockaddr*)&sock_addr, slen) == -1) {
        LOG_INFO("connect error! remove this client.\n");
        remove_sdb_client(client);
        closesocket(s);
        return;
    }

    memset(buf, 0, sizeof(buf));

    serial_len = strlen(client->serial);

    // send message "[4 digit message length]host:sync:emulator-26101:[0|1]"
    snprintf(buf, sizeof(buf), "%04xhost:sync:%s:%01d", (serial_len + 12), client->serial, state);

    LOG_INFO("send %s to client %s\n", buf, inet_ntoa(client->addr.sin_addr));

    if (send(s, buf, sizeof(buf), 0) == -1)
    {
        LOG_INFO("send error! remove this client.\n");
        remove_sdb_client(client);
    }

    closesocket(s);
}

void notify_all_sdb_clients(int state)
{
    qemu_mutex_lock(&mutex_clients);
    SDB_Client *client, *next;

    QTAILQ_FOREACH_SAFE(client, &clients, next, next)
    {
        send_to_sdb_client(client, state);
    }
    qemu_mutex_unlock(&mutex_clients);

}

static void add_sdb_client(struct sockaddr_in* addr, int port, const char* serial)
{
    SDB_Client *cli = NULL;
    SDB_Client *client = NULL, *next;

    if (addr == NULL) {
        LOG_INFO("SDB_Client client's address is EMPTY.\n");
        return;
    } else if (serial == NULL || strlen(serial) <= 0) {
        LOG_INFO("SDB_Client client's serial is EMPTY.\n");
        return;
    } else if (strlen(serial) > RECV_BUF_SIZE) {
        LOG_INFO("SDB_Client client's serial is too long. %s\n", serial);
        return;
    }

    qemu_mutex_lock(&mutex_clients);
    QTAILQ_FOREACH_SAFE(cli, &clients, next, next)
    {
        if (!strcmp(serial, cli->serial) && !strcmp(inet_ntoa(addr->sin_addr), inet_ntoa((cli->addr).sin_addr))) {
            LOG_INFO("Client cannot be duplicated.\n");
            qemu_mutex_unlock(&mutex_clients);
            return;
        }
    }
    qemu_mutex_unlock(&mutex_clients);

    client = g_malloc0(sizeof(SDB_Client));
    if (NULL == client) {
        LOG_INFO("SDB_Client allocation failed.\n");
        return;
    }

    memcpy(&client->addr, addr, sizeof(struct sockaddr_in));
    client->port = port;
    strncpy(client->serial, serial, sizeof(client->serial));
    client->serial[sizeof(client->serial) - 1] = 0;

    qemu_mutex_lock(&mutex_clients);

    QTAILQ_INSERT_TAIL(&clients, client, next);

    qemu_mutex_unlock(&mutex_clients);

    LOG_INFO("Added new sdb client. ip: %s, port: %d, serial: %s\n", inet_ntoa((client->addr).sin_addr), client->port, client->serial);

    send_to_sdb_client(client, runstate_check(RUN_STATE_SUSPENDED));
}

#define SDB_SERVER_PORT 26097
static void register_sdb_server(char* readbuf, struct sockaddr_in* client_addr)
{
    int port = 0;
    char token[] = "\n";
    char* ret = NULL;
    char* serial = NULL;

    ret = strtok(readbuf, token);
    if (ret == NULL) {
        LOG_INFO("command is not found.");
        return;
    }

    serial = strtok(NULL, token);
    if (serial == NULL) {
        LOG_INFO("serial is not found.");
        return;
    }

    port = SDB_SERVER_PORT;

    add_sdb_client(client_addr, port, serial);
}

#define PRESS     1
#define RELEASE   2
#define POWER_KEY 116
static void wakeup_guest(void)
{
    // FIXME: Temporarily working model.
    // It must be fixed as the way it works.
    maru_hwkey_event(PRESS, POWER_KEY);
    maru_hwkey_event(RELEASE, POWER_KEY);
}

static void suspend_lock_state(int state)
{
    ecs_suspend_lock_state(state);
}

static bool is_ready(void)
{
    FILE *fp;
    char state_name[BUF_SIZE] = { 0, };
#ifndef CONFIG_WIN32
    const char *sdb_path = "../../../../../tools/sdb";
    const char *bin_dir = get_bin_path();
    char *cmd_get_state = g_strdup_printf("\"%s%s\" -s emulator-%d get-state 2> /dev/null",
            bin_dir, sdb_path, get_vm_device_serial_number());
#else
    const char *sdb_path = "..\\..\\..\\..\\..\\tools\\sdb.exe";
    const char *bin_dir = get_bin_path();
    char *cmd_get_state = g_strdup_printf("\"%s%s\" -s emulator-%d get-state 2> NUL",
            bin_dir, sdb_path, get_vm_device_serial_number());
#endif
    fp = popen(cmd_get_state, "r");
    if (fp == NULL) {
        LOG_WARNING("Failed to run command\n");
        g_free(cmd_get_state);
        return false;
    }

    if (fgets(state_name, sizeof(state_name), fp)) {
        g_strstrip(state_name);
        if (strncmp(state_name, "device", 6) == 0) {
            g_free(cmd_get_state);
            pclose(fp);
            LOG_INFO("device is ready to get command");
            return true;
        }
    }

    g_free(cmd_get_state);
    pclose(fp);
    return false;
}

static void *get_user_home_path(void *args)
{
    FILE *fp;
    char user_name[MAX_USER_NAME_LEN] = { 0, } ;
    int trial = 0;
    int sleep_time = 500; // msec
#ifndef CONFIG_WIN32
    const char *sdb_path = "../../../../../tools/sdb";
#else
    const char *sdb_path = "..\\..\\..\\..\\..\\tools\\sdb.exe";
#endif
    const char *bin_dir = get_bin_path();

    qemu_mutex_lock(&mutex_request);

    if (get_platform_default_home()) {
        qemu_mutex_unlock(&mutex_request);
        return NULL;
    }
#ifndef CONFIG_WIN32
    char *cmd_root_off = g_strdup_printf("\"%s%s\" -s emulator-%d root off 2> /dev/null",
            bin_dir, sdb_path, get_vm_device_serial_number());
    char *cmd_get_home = g_strdup_printf("\"%s%s\" -s emulator-%d shell id -un 2> /dev/null",
            bin_dir, sdb_path, get_vm_device_serial_number());
#else
    char *cmd_root_off = g_strdup_printf("\"%s%s\" -s emulator-%d root off 2> NUL",
            bin_dir, sdb_path, get_vm_device_serial_number());
    char *cmd_get_home = g_strdup_printf("\"%s%s\" -s emulator-%d shell id -un 2> NUL",
            bin_dir, sdb_path, get_vm_device_serial_number());
#endif
    while (true) {
        if (trial >= MAX_TRIAL) {
            sleep_time = 2000;
        } else {
            trial++;
        }
#ifdef CONFIG_WIN32
        Sleep(sleep_time);
#else
        usleep(sleep_time * 1000);
#endif
         if (!is_ready()) {
             continue;
         }

        //FIXME: (sdb) cannot check sdb root status
        fp = popen(cmd_root_off, "r");
        if (fp == NULL) {
            LOG_WARNING("Failed to run command\n");
            g_free(cmd_root_off);
            cmd_root_off = NULL;
            break;
        }
        if (cmd_root_off != NULL) {
            g_free(cmd_root_off);
            cmd_root_off = NULL;
        }
        pclose(fp);

        fp = popen(cmd_get_home, "r");
        if (fp == NULL) {
            LOG_WARNING("Failed to run command\n");
            break;
        }

        if (fgets(user_name, sizeof(user_name), fp)) {
            g_strstrip(user_name);
            if (strlen(user_name) > 0) {
                char *path = g_strdup_printf("/home/%s/", user_name);
                set_platform_default_home(path);
                g_free(path);
                pclose(fp);
                break;
            }
        }

        pclose(fp);
    }
    g_free(cmd_get_home);

    if (!get_platform_default_home()) {
        set_platform_default_home("/tmp/");
    }

    LOG_INFO("platform_default_user_home: %s\n", get_platform_default_home());

    qemu_mutex_unlock(&mutex_request);

    return NULL;
}

static void command_handler(char* readbuf, struct sockaddr_in* client_addr)
{
    char command[RECV_BUF_SIZE];
    memset(command, '\0', sizeof(command));

    parse_val(readbuf, 0x0a, command);

    LOG_TRACE("----------------------------------------\n");
    LOG_TRACE("command:%s\n", command);
    if (strcmp(command, "2\n" ) == 0) {
        sdb_daemon_is_initialized = true;
        if (!get_platform_default_home()) {
            qemu_thread_create(&thread_id, "get_platform_default_home",
                    get_user_home_path, NULL, QEMU_THREAD_DETACHED);
        }
    } else if (strcmp(command, "5\n") == 0) {
        register_sdb_server(readbuf, client_addr);
        set_sdb_connection(true);
    } else if (strcmp(command, "6\n") == 0) {
        wakeup_guest();
    } else if (strcmp(command, "7\n") == 0) {
        suspend_lock_state(SUSPEND_LOCK);
    } else if (strcmp(command, "8\n") == 0) {
        suspend_lock_state(SUSPEND_UNLOCK);
    } else {
        LOG_INFO("!!! unknown command : %s\n", command);
    }
    LOG_TRACE("========================================\n");
}

static void close_clients(void)
{
    qemu_mutex_lock(&mutex_clients);
    SDB_Client * client, *next;

    QTAILQ_FOREACH_SAFE(client, &clients, next, next)
    {
        QTAILQ_REMOVE(&clients, client, next);

        if (NULL != client)
        {
            g_free(client);
        }
    }

    qemu_mutex_unlock(&mutex_clients);
}

static void close_server(void)
{
    if (current_server == NULL) {
        return;
    }

    close_clients();

    if (current_server->server_fd > 0) {
        if (current_server->server_tag) {
            g_source_remove(current_server->server_tag);
            current_server->server_tag = 0;
        }
        if (current_server->server_chan) {
            g_io_channel_unref(current_server->server_chan);
        }
        closesocket(current_server->server_fd);
    }

    g_free(current_server);

    qemu_mutex_destroy(&mutex_clients);
}

static gboolean sdb_noti_read(GIOChannel *channel, GIOCondition cond, void *opaque)
{
    int recv_cnt = 0;
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    char readbuf[RECV_BUF_SIZE + 1];
    SDB_Noti_Server *server = opaque;

    memset(&readbuf, 0, sizeof(readbuf));

    recv_cnt = recvfrom(server->server_fd, readbuf, RECV_BUF_SIZE, 0,
                        (struct sockaddr*) &client_addr, &client_len);

    if (recv_cnt > 0) {
        command_handler((char*)readbuf, &client_addr);
    } else if (recv_cnt == 0) {
        LOG_INFO("noti server recvfrom returned 0.\n");
    } else {
#ifdef _WIN32
        errno = WSAGetLastError();
#endif
        LOG_TRACE("recvfrom error case (it can be from non-blocking socket): %d", errno);
    }

    return TRUE;
}

static int create_UDP_server(SDB_Noti_Server *server, int port)
{
    struct sockaddr_in server_addr;
    int opt = 1;

    if ((server->server_fd = qemu_socket(PF_INET, SOCK_DGRAM, 0)) < 0) {
        LOG_INFO("create listen socket error:%d\n", errno);
        return -1;
    }

    memset(&server_addr, '\0', sizeof(server_addr));
    server_addr.sin_family = PF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    qemu_set_nonblock(server->server_fd);

    if (qemu_setsockopt(server->server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        LOG_INFO("setsockopt SO_REUSEADDR is failed.: %d\n", errno);
        return -1;
    }

    if (bind(server->server_fd, (struct sockaddr *) &server_addr, sizeof(server_addr)) < 0) {
        LOG_INFO("sdb noti server bind error: %d", errno);
        return -1;
    }

    return 0;
}

static GIOChannel *io_channel_from_socket(int fd)
{
    GIOChannel *chan;

    if (fd == -1) {
        return NULL;
    }

#ifdef _WIN32
    chan = g_io_channel_win32_new_socket(fd);
#else
    chan = g_io_channel_unix_new(fd);
#endif

    g_io_channel_set_encoding(chan, NULL, NULL);
    g_io_channel_set_buffered(chan, FALSE);

    return chan;
}

static void sdb_noti_server_notify_exit(Notifier *notifier, void *data)
{
    LOG_INFO("shutdown sdb notification server.\n");
    close_server();
}

static Notifier sdb_noti_server_exit = { .notify = sdb_noti_server_notify_exit };

static void start_sdb_noti_server(int server_port)
{
    SDB_Noti_Server *server;
    int ret;

    LOG_INFO("start sdb noti server thread.\n");

    server = g_malloc0(sizeof(SDB_Noti_Server));
    if (server == NULL) {
        LOG_INFO("SDB Notification server allocation is failed.\n");
        return;
    }

    ret = create_UDP_server(server, server_port);
    if (ret < 0) {
        LOG_INFO("failed to create UDP server\n");
        close_server();
        g_free(server);
        server = NULL;
        return;
    }

    qemu_mutex_init(&mutex_clients);
    qemu_mutex_init(&mutex_request);

    server->server_chan = io_channel_from_socket(server->server_fd);
    server->server_tag = g_io_add_watch(server->server_chan, G_IO_IN, sdb_noti_read, server);

    current_server = server;

    LOG_INFO("success to bind port[127.0.0.1:%d/udp] for sdb noti server in host \n", server_port);

    emulator_add_exit_notifier(&sdb_noti_server_exit);
}

bool is_sdb_daemon_initialized(void)
{
    return sdb_daemon_is_initialized;
}
