/*
 * Virtio Virtual Modem Device
 *
 * Copyright (c) 2014 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  Sooyoung Ha <yoosah.ha@samsung.com>
 *  SeokYeon Hwang <syeon.hwang@samsung.com>
 *  Sangho Park <sangho1206.park@samsung.com>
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

#include "qemu/osdep.h"
#include "qemu/iov.h"
#include "hw/maru_device_ids.h"
#include "maru_virtio_vmodem.h"
#include "maru_virtio_evdi.h"
#include "util/new_debug_ch.h"
#include "ecs/ecs.h"

DECLARE_DEBUG_CHANNEL(vmodem);

#define VMODEM_DEVICE_NAME "virtio-vmodem"

#ifndef min
#define min(a, b) ((a) < (b) ? (a) : (b))
#endif

VirtIOVModem *vio_vmodem;
static bool boolVmodemInitialized;

typedef struct MsgInfo {
    msg_info info;
    QTAILQ_ENTRY(MsgInfo) next;
} MsgInfo;

static QTAILQ_HEAD(MsgInfoRecvHead , MsgInfo) vmodem_recv_msg_queue =
    QTAILQ_HEAD_INITIALIZER(vmodem_recv_msg_queue);

bool send_to_vmodem(const uint32_t route, char *data, const uint32_t len)
{
    int size;
    int left = len;
    int count = 0;
    char *readptr = data;
    if (!boolVmodemInitialized) {
        LOG_TRACE("vmodem device is not initialized!\n");
        LOG_TRACE("try execute send to evdi besides vmodem.\n");
        return send_to_evdi(route, data, len);
    }

    while (left > 0) {
        MsgInfo *_msg = (MsgInfo *) malloc(sizeof(MsgInfo));
        if (!_msg) {
            LOG_SEVERE("malloc failed on %s\n", __func__);
            return false;
        }

        memset(&_msg->info, 0, sizeof(msg_info));

        size = min(left, __MAX_BUF_SIZE);
        memcpy(_msg->info.buf, readptr, size);
        readptr += size;
        _msg->info.use = size;
        _msg->info.index = count;

        qemu_mutex_lock(&vio_vmodem->mutex);

        QTAILQ_INSERT_TAIL(&vmodem_recv_msg_queue, _msg, next);

        qemu_mutex_unlock(&vio_vmodem->mutex);

        left -= size;
        count++;
    }

    qemu_bh_schedule(vio_vmodem->bh);

    return true;
}

static void flush_vmodem_recv_queue(void)
{
    size_t len;
    if (unlikely(!virtio_queue_ready(vio_vmodem->rvq))) {
        LOG_TRACE("recv virtio queue is not ready\n");
        return;
    }

    if (unlikely(virtio_queue_empty(vio_vmodem->rvq))) {
        LOG_TRACE("recv virtqueue is empty\n");
        return;
    }

    qemu_mutex_lock(&vio_vmodem->mutex);
    while (!QTAILQ_EMPTY(&vmodem_recv_msg_queue)) {
        MsgInfo *msginfo = QTAILQ_FIRST(&vmodem_recv_msg_queue);
        if (!msginfo) {
            LOG_SEVERE("unexpected empty message queue\n");
            break;
        }

        VirtQueueElement *elem;
        elem = virtqueue_pop(vio_vmodem->rvq, sizeof(VirtQueueElement));
        if (!elem) {
            LOG_SEVERE("unexpected empty virtqueue\n");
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
        virtqueue_push(vio_vmodem->rvq, elem, len);
        virtio_notify(&vio_vmodem->vdev, vio_vmodem->rvq);
        g_free(elem);

        QTAILQ_REMOVE(&vmodem_recv_msg_queue, msginfo, next);
        if (msginfo) {
            free(msginfo);
        }
    }
    qemu_mutex_unlock(&vio_vmodem->mutex);
}


static void virtio_vmodem_recv(VirtIODevice *vdev, VirtQueue *vq)
{
     LOG_SEVERE("Recvd msg\n");
    flush_vmodem_recv_queue();
    LOG_SEVERE("Recvd msg end\n");
}

static void virtio_vmodem_send(VirtIODevice *vdev, VirtQueue *vq)
{
    VirtIOVModem *vvmodem = (VirtIOVModem *)vdev;
    struct msg_info _msg;
    struct iovec *iov, *iov2;
    unsigned int iov_cnt;
    size_t len;

    if (virtio_queue_empty(vvmodem->svq)) {
        LOG_SEVERE("send virtqueue is empty.\n");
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

        LOG_TRACE("vmodem send to ecp.\n");
        send_injector_ntf(_msg.buf, _msg.use);
        virtqueue_push(vq, elem, 0);
        virtio_notify(&vio_vmodem->vdev, vq);
        g_free(iov2);
        g_free(elem);
    }

}

static uint64_t virtio_vmodem_get_features(VirtIODevice *vdev,
        uint64_t request_feature, Error **errp)
{
    LOG_TRACE("virtio_vmodem_get_features.\n");
    return 0;
}

static void maru_vmodem_bh(void *opaque)
{
    LOG_SEVERE("Recvd msg bh\n");
   flush_vmodem_recv_queue();
   LOG_SEVERE("Recvd msg end bh\n");
}

static void virtio_vmodem_realize(DeviceState *dev, Error **errp)
{
    VirtIODevice *vdev = VIRTIO_DEVICE(dev);

    vio_vmodem = VIRTIO_MARU_VMODEM(vdev);

    if (vio_vmodem == NULL) {
        LOG_SEVERE("failed to initialize vmodem device\n");
        return;
    }

    virtio_init(vdev, TYPE_VIRTIO_MARU_VMODEM, VIRTIO_ID_MARU_VMODEM, 0); /* VMODEM_DEVICE_NAME */
    qemu_mutex_init(&vio_vmodem->mutex);

    vio_vmodem->rvq = virtio_add_queue(&vio_vmodem->vdev, 256, virtio_vmodem_recv);
    vio_vmodem->svq = virtio_add_queue(&vio_vmodem->vdev, 256, virtio_vmodem_send);
    vio_vmodem->qdev = dev;

    vio_vmodem->bh = qemu_bh_new(maru_vmodem_bh, vio_vmodem);

    LOG_INFO("finish the vmodem device initialization.\n");
    boolVmodemInitialized = true;
}

static void virtio_vmodem_unrealize(DeviceState *dev, Error **errp)
{
    VirtIODevice *vdev = VIRTIO_DEVICE(dev);

    LOG_INFO("destroy vmodem device\n");

    if (vio_vmodem->bh) {
        qemu_bh_delete(vio_vmodem->bh);
    }

    qemu_mutex_destroy(&vio_vmodem->mutex);
    virtio_cleanup(vdev);
}

static void virtio_vmodem_reset(VirtIODevice *vdev)
{
    LOG_INFO("virtio_vmodem_reset.\n");
}


static void virtio_vmodem_class_init(ObjectClass *klass, void *data)
{
    VirtioDeviceClass *vdc = VIRTIO_DEVICE_CLASS(klass);
    vdc->realize = virtio_vmodem_realize;
    vdc->unrealize = virtio_vmodem_unrealize;
    vdc->get_features = virtio_vmodem_get_features;
    vdc->reset = virtio_vmodem_reset;
}



static const TypeInfo virtio_device_info = {
    .name = TYPE_VIRTIO_MARU_VMODEM,
    .parent = TYPE_VIRTIO_DEVICE,
    .instance_size = sizeof(VirtIOVModem),
    .class_init = virtio_vmodem_class_init,
};

static void virtio_register_types(void)
{
    type_register_static(&virtio_device_info);
}

type_init(virtio_register_types)
