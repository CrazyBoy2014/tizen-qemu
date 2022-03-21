/*
 * Virtio NFC Device
 *
 * Copyright (c) 2013 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  Munkyu Im <munkyu.im@samsung.com>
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
#include "maru_virtio_nfc.h"
#include "ecs/ecs.h"
#include "ecs/ecs_internal.h"
#include "hw/qdev-properties.h"
#include "block/aio.h"
#include "qemu/main-loop.h"

#include "debug_ch.h"
MULTI_DEBUG_CHANNEL(qemu, nfc);

#define NFC_DEVICE_NAME "virtio-nfc"

enum {
    IOTYPE_INPUT = 0,
    IOTYPE_OUTPUT = 1
};


#ifndef min
#define min(a, b) ((a) < (b) ? (a) : (b))
#endif

VirtIONFC *vio_nfc;

typedef struct MsgInfo {
    nfc_msg_info info;
    QTAILQ_ENTRY(MsgInfo) next;
} MsgInfo;

static QTAILQ_HEAD(MsgInfoRecvHead , MsgInfo) nfc_recv_msg_queue =
QTAILQ_HEAD_INITIALIZER(nfc_recv_msg_queue);


static char nfc_data[NFC_MAX_BUF_SIZE] = {'0',};
static QemuMutex recv_buf_mutex;

static void send_nfc_data_to_ecs(const char *data)
{
    type_length length = 0;
    type_group group = 15;
    type_action action = 0;
    int buf_len = strlen(data);
    int message_len =  buf_len + 14;

    char *ecs_message = (char *) malloc(message_len + 1);
    if (!ecs_message) {
        return;
    }

    memset(ecs_message, 0, message_len + 1);

    length = (unsigned short) buf_len;
    action = 0;

    memcpy(ecs_message, MESSAGE_TYPE_NFC, 3);
    memcpy(ecs_message + 10, &length, sizeof(unsigned short));
    memcpy(ecs_message + 12, &group, sizeof(unsigned char));
    memcpy(ecs_message + 13, &action, sizeof(unsigned char));
    memcpy(ecs_message + 14, data, buf_len);

    TRACE("ntf_to_injector- len: %d, group: %d, action: %d, data: %s\n",
          length, group, action, data);

    send_device_ntf(ecs_message, message_len);

    if (ecs_message) {
        free(ecs_message);
    }
}

void get_nfc_data(void)
{
    send_nfc_data_to_ecs(nfc_data);
}

bool send_to_nfc(unsigned char id, unsigned char type, const char *data,
                 const uint32_t len)
{
    if (vio_nfc == NULL) {
        ERR("NFC is not initialized\n");
        return false;
    }

    if (unlikely(!virtio_queue_ready(vio_nfc->rvq))) {
        ERR("virtio queue is not ready\n");
        return false;
    }

    MsgInfo *_msg = (MsgInfo *) malloc(sizeof(MsgInfo));
    if (!_msg) {
        return false;
    }

    if (len > NFC_MAX_BUF_SIZE) {
        ERR("the length of data is longer than max buffer size");
        free(_msg);
        return false;
    }

    memset(&_msg->info, 0, sizeof(nfc_msg_info));

    memcpy(_msg->info.buf, data, len);
    _msg->info.use = len;
    _msg->info.client_id = id;
    _msg->info.client_type = type;

    qemu_mutex_lock(&recv_buf_mutex);
    strncpy(nfc_data, data, sizeof(nfc_data));
    nfc_data[sizeof(nfc_data)-1] = 0;
    QTAILQ_INSERT_TAIL(&nfc_recv_msg_queue, _msg, next);

    qemu_mutex_unlock(&recv_buf_mutex);

    qemu_bh_schedule(vio_nfc->bh);

    return true;
}

static void flush_nfc_recv_queue(void)
{
    size_t len;
    if (unlikely(!virtio_queue_ready(vio_nfc->rvq))) {
        LOG_INFO("virtio queue is not ready\n");
        return;
    }

    if (unlikely(virtio_queue_empty(vio_nfc->rvq))) {
        LOG_TRACE("virtqueue is empty\n");
        return;
    }


    qemu_mutex_lock(&recv_buf_mutex);

    while (!QTAILQ_EMPTY(&nfc_recv_msg_queue)) {
        MsgInfo *msginfo = QTAILQ_FIRST(&nfc_recv_msg_queue);
        if (!msginfo) {
            break;
        }

        VirtQueueElement *elem;
        elem = virtqueue_pop(vio_nfc->rvq, sizeof(VirtQueueElement));
        if (!elem) {
            LOG_SEVERE("unexpected empty queue\n");
            break;
        }

        LOG_TRACE(">> virtqueue_pop. out_num : %d, in_num : %d\n",
                elem->out_num, elem->in_num);

        memset(elem->in_sg[0].iov_base, 0, elem->in_sg[0].iov_len);
        len = iov_from_buf(elem->in_sg, elem->in_num, 0,
                           &msginfo->info, sizeof(struct nfc_msg_info));
        if (len != sizeof(struct nfc_msg_info)) {
            LOG_WARNING("len != sizeof(nfc_msg_info).\n");
            LOG_WARNING("len: %zu, sizeof(nfc_msg_info): %zu\n",
                            len, sizeof(struct nfc_msg_info));
            len = sizeof(struct nfc_msg_info);
        }

        LOG_TRACE(">> send to guest use = %d, msg = %s, iov_len = %d\n",
                msginfo->info.use, msginfo->info.buf, elem->in_sg[0].iov_len);

        virtqueue_push(vio_nfc->rvq, elem, len);
        virtio_notify(&vio_nfc->vdev, vio_nfc->rvq);
        g_free(elem);

        QTAILQ_REMOVE(&nfc_recv_msg_queue, msginfo, next);
        if (msginfo) {
            free(msginfo);
        }
    }

    qemu_mutex_unlock(&recv_buf_mutex);

}


static void virtio_nfc_recv(VirtIODevice *vdev, VirtQueue *vq)
{
    flush_nfc_recv_queue();
}

static void virtio_nfc_send(VirtIODevice *vdev, VirtQueue *vq)
{
    VirtIONFC *vnfc = (VirtIONFC *)vdev;
    struct nfc_msg_info _msg;
    struct iovec *iov, *iov2;
    unsigned int iov_cnt;
    size_t len;

    if (virtio_queue_empty(vnfc->svq)) {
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

        LOG_TRACE("<< recv from guest len = %d, msg = %s\n", _msg.use, _msg.buf);
        send_nfc_ntf(&_msg);

        virtqueue_push(vq, elem, 0);
        virtio_notify(&vio_nfc->vdev, vq);
        g_free(iov2);
        g_free(elem);
    }
}

static uint64_t virtio_nfc_get_features(VirtIODevice *vdev,
        uint64_t request_feature, Error **errp)
{
    TRACE("virtio_nfc_get_features.\n");
    return 0;
}

static void maru_nfc_bh(void *opaque)
{
    flush_nfc_recv_queue();
}

static void virtio_nfc_realize(DeviceState *dev, Error **errp)
{
    VirtIODevice *vdev = VIRTIO_DEVICE(dev);
    vio_nfc = VIRTIO_MARU_NFC(vdev);
    if (vio_nfc == NULL) {
        ERR("failed to initialize nfc device\n");
        return;
    }

    INFO("initialize nfc device\n");

    virtio_init(vdev, NFC_DEVICE_NAME, VIRTIO_ID_MARU_NFC, 0);

    vio_nfc->rvq = virtio_add_queue(&vio_nfc->vdev, 256, virtio_nfc_recv);
    vio_nfc->svq = virtio_add_queue(&vio_nfc->vdev, 256, virtio_nfc_send);

    vio_nfc->bh = qemu_bh_new(maru_nfc_bh, vio_nfc);

    qemu_mutex_init(&recv_buf_mutex);
}

static void virtio_nfc_unrealize(DeviceState *dev, Error **errp)
{
    VirtIODevice *vdev = VIRTIO_DEVICE(dev);

    INFO("destroy nfc device\n");

    qemu_mutex_destroy(&recv_buf_mutex);

    if (vio_nfc->bh) {
        qemu_bh_delete(vio_nfc->bh);
    }

    virtio_cleanup(vdev);
}

static void virtio_nfc_reset(VirtIODevice *vdev)
{
    TRACE("virtio_sensor_reset.\n");
}


static void virtio_nfc_class_init(ObjectClass *klass, void *data)
{
    VirtioDeviceClass *vdc = VIRTIO_DEVICE_CLASS(klass);
    vdc->realize = virtio_nfc_realize;
    vdc->unrealize = virtio_nfc_unrealize;
    vdc->get_features = virtio_nfc_get_features;
    vdc->reset = virtio_nfc_reset;
}

static const TypeInfo virtio_device_info = {
    .name = TYPE_VIRTIO_MARU_NFC,
    .parent = TYPE_VIRTIO_DEVICE,
    .instance_size = sizeof(VirtIONFC),
    .class_init = virtio_nfc_class_init,
};

static void virtio_register_types(void)
{
    type_register_static(&virtio_device_info);
}

type_init(virtio_register_types)

