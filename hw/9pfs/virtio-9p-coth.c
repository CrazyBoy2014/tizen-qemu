/*
 * Virtio 9p backend
 *
 * Copyright IBM, Corp. 2010
 *
 * Authors:
 *  Harsh Prateek Bora <harsh@linux.vnet.ibm.com>
 *  Venkateswararao Jujjuri(JV) <jvrao@linux.vnet.ibm.com>
 *
 * This work is licensed under the terms of the GNU GPL, version 2.  See
 * the COPYING file in the top-level directory.
 *
 */

#include "fsdev/qemu-fsdev.h"
#include "qemu/thread.h"
#include "block/coroutine.h"
#include "virtio-9p-coth.h"

#ifdef CONFIG_WIN32
#include <winsock2.h>
#endif

#include "../../tizen/src/debug_ch.h"
MULTI_DEBUG_CHANNEL(tizen, qemu_9p_coth);

/* v9fs glib thread pool */
static V9fsThPool v9fs_pool;

void co_run_in_worker_bh(void *opaque)
{
    INFO("[%d][ >> %s]\n", __LINE__, __func__);
    Coroutine *co = opaque;
    g_thread_pool_push(v9fs_pool.pool, co, NULL);
}

static void v9fs_qemu_process_req_done(void *arg)
{
    INFO("[%d][ Enter >> %s]\n", __LINE__, __func__);
    char byte;
    ssize_t len;
    Coroutine *co;

    do {
        len = read(v9fs_pool.rfd, &byte, sizeof(byte));
	INFO("[%d][ >> ] len: %d, byte: %d, err: %d\n", __LINE__, len, byte, errno);
    } while (len == -1 &&  errno == EINTR);

    while ((co = g_async_queue_try_pop(v9fs_pool.completed)) != NULL) {
        qemu_coroutine_enter(co, NULL);
	INFO("[%d][ read >> %s]\n", __LINE__, __func__);
    }
    INFO("[%d][ >> %s] rfd: %d, wfd: %d\n", __LINE__, __func__, v9fs_pool.rfd, v9fs_pool.wfd);
    INFO("[%d][ Leave >> %s]\n", __LINE__, __func__);
}

static void v9fs_thread_routine(gpointer data, gpointer user_data)
{
    INFO("[%d][ >> %s]\n", __LINE__, __func__);
    ssize_t len = 0;
    char byte = 0;
    Coroutine *co = data;

    qemu_coroutine_enter(co, NULL);

    g_async_queue_push(v9fs_pool.completed, co);
    do {
        len = write(v9fs_pool.wfd, &byte, sizeof(byte));
	INFO("[%d][ w1 >> ] len: %d, byte: %d, err: %d\n", __LINE__, len, byte, errno);
	v9fs_qemu_process_req_done(NULL);
    } while (len == -1 && errno == EINTR);
    INFO("[%d][ leave >> %s]\n", __LINE__, __func__);
}

int v9fs_init_worker_threads(void)
{
    INFO("[%d][ >> %s]\n", __LINE__, __func__);
    int ret = 0;
    int notifier_fds[2];
    V9fsThPool *p = &v9fs_pool;
#ifndef CONFIG_WIN32
    sigset_t set, oldset;

    sigfillset(&set);
    /* Leave signal handling to the iothread.  */
    pthread_sigmask(SIG_SETMASK, &set, &oldset);

    if (qemu_pipe(notifier_fds) == -1) {
        ret = -1;
        goto err_out;
    }
#else
    WSADATA wsadata;

    WSAStartup(MAKEWORD(2,2),&wsadata);

    SOCKET pSock = socket(AF_INET,SOCK_STREAM,NULL);
    _pipe(notifier_fds, 4096, _O_BINARY);
#endif
    p->pool = g_thread_pool_new(v9fs_thread_routine, p, -1, FALSE, NULL);
    if (!p->pool) {
        ret = -1;
        goto err_out;
    }
    p->completed = g_async_queue_new();
    if (!p->completed) {
        /*
         * We are going to terminate.
         * So don't worry about cleanup
         */
        ret = -1;
        goto err_out;
    }
#ifndef CONFIG_WIN32
    p->rfd = notifier_fds[0];
    p->wfd = notifier_fds[1];

    fcntl(p->rfd, F_SETFL, O_NONBLOCK);
    fcntl(p->wfd, F_SETFL, O_NONBLOCK);
#else
    unsigned long nonblocking = 1;
    int rr = -9, rw = -8;
    p->rfd = (int)pSock;
    p->wfd = (int)pSock;

    rr = ioctlsocket(p->rfd, FIONBIO, &nonblocking);
    rw = ioctlsocket(p->wfd, FIONBIO, &nonblocking);
    INFO("[%d] >> r: %d, w: %d\n", __LINE__, rr, rw);
#endif

    INFO("[%d][ >> %s] p->rfd: %d\n", __LINE__, __func__, p->rfd);
    qemu_set_fd_handler(p->rfd, v9fs_qemu_process_req_done, NULL, NULL);
err_out:
#ifndef CONFIG_WIN32
    pthread_sigmask(SIG_SETMASK, &oldset, NULL);
#endif
    INFO("[%d][ Leave >> %s]\n", __LINE__, __func__);
    return ret;
}
