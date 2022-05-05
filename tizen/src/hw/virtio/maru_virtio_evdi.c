/*
 * Virtio EmulatorVirtualDeviceInterface Device
 *
 * Copyright (c) 2012 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  DaiYoung Kim <daiyoung777.kim.hwang@samsung.com>
 *  YeongKyoon Lee <yeongkyoon.lee@samsung.com>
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

#include <pthread.h>
#ifdef __USE_MINGW_ANSI_STDIO
#undef __USE_MINGW_ANSI_STDIO
#endif
#include "qemu/osdep.h"
#include "qemu/iov.h"
#include "hw/maru_device_ids.h"
#include "maru_virtio_evdi.h"
#include "debug_ch.h"
#include "emul_state.h"
#include "ecs/ecs.h"
#include "util/extra_pkgs_install.h"
#include "hw/qdev-properties.h"
#include "block/aio.h"
#include "qemu/main-loop.h"

MULTI_DEBUG_CHANNEL(qemu, evdi);

#define EVDI_DEVICE_NAME "virtio-evdi"

enum {
    IOTYPE_INPUT = 0,
    IOTYPE_OUTPUT = 1
};

#ifndef min
#define min(a, b) ((a) < (b) ? (a) : (b))
#endif

VirtIOEVDI *vio_evdi;

typedef struct MsgInfo {
    msg_info info;
    QTAILQ_ENTRY(MsgInfo) next;
} MsgInfo;

static QTAILQ_HEAD(MsgInfoRecvHead , MsgInfo) evdi_recv_msg_queue =
    QTAILQ_HEAD_INITIALIZER(evdi_recv_msg_queue);

typedef struct EvdiBuf {
    VirtQueueElement elem;

    QTAILQ_ENTRY(EvdiBuf) next;
} EvdiBuf;

static QTAILQ_HEAD(EvdiMsgHead , EvdiBuf) evdi_in_queue =
    QTAILQ_HEAD_INITIALIZER(evdi_in_queue);

static QemuMutex recv_buf_mutex;

bool send_to_evdi(const uint32_t route, char *data, const uint32_t len)
{
    int size;
    int left = len;
    int count = 0;
    char *readptr = data;

    if (vio_evdi == NULL) {
        ERR("EVDI is not initialized\n");
        return false;
    }

    if (unlikely(!virtio_queue_ready(vio_evdi->rvq))) {
        ERR("virtio queue is not ready\n");
    }

    while (left > 0) {
        MsgInfo *_msg = (MsgInfo *) malloc(sizeof(MsgInfo));
        if (!_msg) {
            return false;
        }

        memset(&_msg->info, 0, sizeof(msg_info));

        size = min(left, __MAX_BUF_SIZE);
        memcpy(_msg->info.buf, readptr, size);
        readptr += size;
        _msg->info.use = size;
        _msg->info.index = count;

        qemu_mutex_lock(&recv_buf_mutex);

        QTAILQ_INSERT_TAIL(&evdi_recv_msg_queue, _msg, next);

        qemu_mutex_unlock(&recv_buf_mutex);

        left -= size;
        count++;
    }

    qemu_bh_schedule(vio_evdi->bh);

    return true;
}


static void flush_evdi_recv_queue(void)
{
    size_t len;
    if (unlikely(!virtio_queue_ready(vio_evdi->rvq))) {
        LOG_INFO("virtio queue is not ready\n");
        return;
    }

    if (unlikely(virtio_queue_empty(vio_evdi->rvq))) {
        LOG_TRACE("virtqueue is empty\n");
        return;
    }

    qemu_mutex_lock(&recv_buf_mutex);
    while (!QTAILQ_EMPTY(&evdi_recv_msg_queue)) {
        MsgInfo *msginfo = QTAILQ_FIRST(&evdi_recv_msg_queue);
        if (!msginfo) {
            break;
        }

        VirtQueueElement *elem;
        elem = virtqueue_pop(vio_evdi->rvq, sizeof(VirtQueueElement));
        if (!elem) {
            LOG_SEVERE("unexpected empty queue\n");
            break;
        }

        memset(elem->in_sg[0].iov_base, 0, elem->in_sg[0].iov_len);

        len = iov_from_buf(elem->in_sg, elem->in_num, 0,
                           &msginfo->info, sizeof(struct msg_info));
        if (len != sizeof(struct msg_info)) {
            LOG_WARNING("len != sizeof(msg_info). len: %zu, sizeof(msg_info): %zu\n",
                            len, sizeof(struct msg_info));
            len = sizeof(struct msg_info);
        }
        virtqueue_push(vio_evdi->rvq, elem, len);
        virtio_notify(&vio_evdi->vdev, vio_evdi->rvq);
        g_free(elem);

        QTAILQ_REMOVE(&evdi_recv_msg_queue, msginfo, next);
        if (msginfo) {
            free(msginfo);
        }
    }
    qemu_mutex_unlock(&recv_buf_mutex);

}

static void virtio_evdi_recv(VirtIODevice *vdev, VirtQueue *vq)
{
    flush_evdi_recv_queue();
}

static void virtio_evdi_send(VirtIODevice *vdev, VirtQueue *vq)
{
    VirtIOEVDI *vevdi = (VirtIOEVDI *)vdev;
    struct msg_info _msg;
    struct iovec *iov, *iov2;
    unsigned int iov_cnt;
    size_t len;

    if (virtio_queue_empty(vevdi->svq)) {
        LOG_INFO("<< virtqueue is empty.\n");
        return;
    }

    VirtQueueElement *elem;

    while ((elem = virtqueue_pop(vq, sizeof(VirtQueueElement)))) {
        memset(&_msg, 0x00, sizeof(_msg));

        iov_cnt = elem->out_num;
        iov2 = iov = g_memdup(elem->out_sg, sizeof(struct iovec) * iov_cnt);
        len = iov_to_buf(iov, iov_cnt, 0, &_msg, sizeof(_msg));
        if (len != sizeof(_msg)) {
            LOG_WARNING("len != sizeof(_msg). len: %zu, sizeof(_msg): %zu\n"
                            , len, sizeof(_msg));
        }

        send_injector_ntf(_msg.buf, _msg.use);

        virtqueue_push(vq, elem, 0);
        virtio_notify(&vio_evdi->vdev, vq);

        g_free(iov2);
        g_free(elem);
    }

}

static uint64_t virtio_evdi_get_features(VirtIODevice *vdev,
        uint64_t request_feature, Error **errp)
{
    LOG_TRACE("virtio_evdi_get_features.\n");
    return 0;
}

static void maru_evdi_bh(void *opaque)
{
    flush_evdi_recv_queue();
}

static void virtio_evdi_realize(DeviceState *dev, Error **errp)
{
    VirtIODevice *vdev = VIRTIO_DEVICE(dev);
    vio_evdi = VIRTIO_MARU_EVDI(dev);
    if (vio_evdi == NULL) {
        ERR("failed to initialize evdi device\n");
        return;
    }

    INFO("initialize evdi device\n");

    virtio_init(vdev, TYPE_VIRTIO_MARU_EVDI, VIRTIO_ID_MARU_EVDI, 0); /* EVDI_DEVICE_NAME */

    vio_evdi->rvq = virtio_add_queue(&vio_evdi->vdev, 256, virtio_evdi_recv);
    vio_evdi->svq = virtio_add_queue(&vio_evdi->vdev, 256, virtio_evdi_send);

    vio_evdi->bh = qemu_bh_new(maru_evdi_bh, vio_evdi);

    qemu_mutex_init(&recv_buf_mutex);

    epi_init();
}

static void virtio_evdi_unrealize(DeviceState *dev, Error **errp)
{
    VirtIODevice *vdev = VIRTIO_DEVICE(dev);

    INFO("destroy evdi device\n");

    qemu_mutex_destroy(&recv_buf_mutex);

    if (vio_evdi->bh) {
            qemu_bh_delete(vio_evdi->bh);
        }

    virtio_cleanup(vdev);
}

static void virtio_evdi_reset(VirtIODevice *vdev)
{
    TRACE("virtio_evdi_reset.\n");
}

static Property virtio_evdi_properties[] = {
    DEFINE_PROP_END_OF_LIST(),
};

static void virtio_evdi_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    VirtioDeviceClass *vdc = VIRTIO_DEVICE_CLASS(klass);
    device_class_set_props(dc,virtio_evdi_properties);
    vdc->realize = virtio_evdi_realize;
    vdc->unrealize = virtio_evdi_unrealize;
    vdc->get_features = virtio_evdi_get_features;
    vdc->reset = virtio_evdi_reset;
}



static const TypeInfo virtio_device_info = {
    .name = TYPE_VIRTIO_MARU_EVDI,
    .parent = TYPE_VIRTIO_DEVICE,
    .instance_size = sizeof(VirtIOEVDI),
    .class_init = virtio_evdi_class_init,
};

static void virtio_register_types(void)
{
    type_register_static(&virtio_device_info);
}

type_init(virtio_register_types)
