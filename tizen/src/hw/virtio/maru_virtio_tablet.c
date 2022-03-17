/*
 * Maru Virtio Tablet Device
 *
 * Copyright (c) 2015 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  Jinhyung Jo <jinhyung.jo@samsung.com>
 *  SeokYeon Hwang <syeon.hwang@samsung.com>
 *  Sungmin Ha <sungmin82.ha@samsung.com>
 *  Sangho Park <sangho.p@samsung.com>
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
#include "emul_state.h"
#include "maru_virtio_tablet.h"
#include "hw/maru_device_ids.h"
#include "debug_ch.h"
#include "hw/qdev-properties.h"
#include "block/aio.h"
#include "qemu/main-loop.h"

MULTI_DEBUG_CHANNEL(qemu, tablet);

#define DEVICE_NAME "virtio-tablet"
#define MAX_BUF_COUNT 25
/* virtio queue size must be a power of 2,
 * but the value of (event buf *  buf count) is 500.
 * so add padding to correct the value.
*/
#define MAX_VQ_SIZE 512

/*
 * Tablet event queue
 */
typedef struct TabletEventEntry {
    unsigned int index;
    EmulTabletEvent tablet;

    QTAILQ_ENTRY(TabletEventEntry) node;
} TabletEventEntry;

/* the maximum number of Tablet event that can be put into a queue */
#define MAX_TABLET_EVENT_CNT  (MAX_BUF_COUNT)

static TabletEventEntry _events_buf[MAX_TABLET_EVENT_CNT];
static QTAILQ_HEAD(, TabletEventEntry) events_queue =
    QTAILQ_HEAD_INITIALIZER(events_queue);

static unsigned int event_ringbuf_cnt; /* _events_buf */
static unsigned int event_queue_cnt; /* events_queue */

VirtIOTablet *g_vt;

void maru_tablet_event(int event_type, int x, int y, int btn, int btn_status)
{
    TabletEventEntry *entry = NULL;

    if (!g_vt) {
        INFO("Tablet device can not be used.\n");
        return;
    }

    if (unlikely(event_queue_cnt >= MAX_TABLET_EVENT_CNT)) {
        INFO("full tablet event queue, lose event\n");

        qemu_bh_schedule(g_vt->bh);
        return;
    }

    entry = &(_events_buf[event_ringbuf_cnt % MAX_TABLET_EVENT_CNT]);

    /* tablet event is copied into the queue */
    entry->tablet.x = x;
    entry->tablet.y = y;
    entry->tablet.btn = btn;
    entry->tablet.btn_status = btn_status;
    entry->tablet.event_type = event_type;

    qemu_mutex_lock(&g_vt->mutex);

    event_ringbuf_cnt++;

    /* 1 ~ */
    entry->index = ++event_queue_cnt;

    QTAILQ_INSERT_TAIL(&events_queue, entry, node);

    qemu_mutex_unlock(&g_vt->mutex);

    /* call maru_virtio_tablet_bh */
    qemu_bh_schedule(g_vt->bh);

    TRACE("tablet event(%u): x=%u, y=%u, btn=%u, status=%u, event_type=%u\n",
        entry->index, entry->tablet.x, entry->tablet.y, entry->tablet.btn,
        entry->tablet.btn_status, entry->tablet.event_type);
}

static void maru_virtio_tablet_handle(VirtIODevice *vdev, VirtQueue *vq)
{
    VirtIOTablet *vt = VIRTIO_MARU_TABLET(vdev);

    if (unlikely(virtio_queue_empty(vt->vq))) {
        TRACE("virtqueue is empty\n");
        return;
    }
    /* The virtio queue buffer is prepared by the kernel driver */
    qemu_mutex_lock(&vt->mutex);
    vt->avail = true;
    qemu_mutex_unlock(&vt->mutex);

    TRACE("maru_virtio_tablet_handle\n");
}

static void maru_tablet_bh(void *opaque)
{
    VirtIOTablet *vt = (VirtIOTablet *)opaque;
    TabletEventEntry *event_entry = NULL;
    VirtQueueElement *elem;
    size_t push_len = 0, len;

    if (unlikely(!virtio_queue_ready(vt->vq))) {
        ERR("virtio queue is not ready\n");
        return;
    }

    qemu_mutex_lock(&vt->mutex);
    if (!vt->avail) {
        TRACE("guest queue buffer is not ready\n");
        qemu_mutex_unlock(&vt->mutex);
        return;
    }
    qemu_mutex_unlock(&vt->mutex);

    /* Get a queue buffer which is written by guest side. */
    elem = virtqueue_pop(vt->vq, sizeof(VirtQueueElement));
    if (!elem) {
        return;
    }

    qemu_mutex_lock(&vt->mutex);
    while (!QTAILQ_EMPTY(&events_queue)) {
        /* get tablet event from host queue */
        event_entry = QTAILQ_FIRST(&events_queue);

        /* copy event into virtio buffer */
        len = iov_from_buf(elem->in_sg, elem->in_num, push_len,
                           &(event_entry->tablet), sizeof(EmulTabletEvent));
        if (len != sizeof(EmulTabletEvent)) {
            LOG_WARNING("len != sizeof(EmulTabletEvent).\n");
            LOG_WARNING("len: %zu, sizeof(EmulTabletEvent): %zu\n",
                        len, sizeof(EmulTabletEvent));
        }
        push_len += sizeof(EmulTabletEvent);

        /* remove host event */
        QTAILQ_REMOVE(&events_queue, event_entry, node);
        event_queue_cnt--;
    }
    virtqueue_push(vt->vq, elem, push_len);
    virtio_notify(&vt->vdev, vt->vq);
    vt->avail = false;
    qemu_mutex_unlock(&vt->mutex);

    LOG_TRACE("maru_virtio_tablet_bh: push_len(%zu), push events(%zu)\n",
          push_len, push_len / sizeof(EmulTabletEvent));
    g_free(elem);
}

static uint64_t virtio_tablet_get_features(
        VirtIODevice *vdev, uint64_t request_features, Error **errp)
{
    return request_features;
}

static void virtio_tablet_device_realize(DeviceState *dev, Error **errp)
{
    VirtIODevice *vdev = VIRTIO_DEVICE(dev);
    VirtIOTablet *vt = NULL;

    if (vdev == NULL) {
        ERR("failed to initialize the tablet device\n");
        return;
    }
    if (g_vt) {
        INFO("the tablet device is already exsit\n");
        return;
    }

    vt = VIRTIO_MARU_TABLET(vdev);

    virtio_init(vdev, TYPE_VIRTIO_MARU_TABLET, VIRTIO_ID_MARU_TABLET, 0);

    vt->vq = virtio_add_queue(vdev,
                              MAX_VQ_SIZE,
                              maru_virtio_tablet_handle);

    vt->qdev = dev;

    qemu_mutex_init(&vt->mutex);

    /* bottom-half */
    vt->bh = qemu_bh_new(maru_tablet_bh, vt);
    g_vt = vt;

    INFO("initialize the tablet device\n");
}

static void virtio_tablet_device_unrealize(DeviceState *dev, Error **errp)
{
    VirtIODevice *vdev = VIRTIO_DEVICE(dev);
    VirtIOTablet *vt = VIRTIO_MARU_TABLET(vdev);

    INFO("exit the tablet device\n");

    if (vt->bh) {
        qemu_bh_delete(vt->bh);
    }

    virtio_cleanup(vdev);

    qemu_mutex_destroy(&vt->mutex);
}

static void virtio_tablet_device_reset(VirtIODevice *vdev)
{
    VirtIOTablet *vt = VIRTIO_MARU_TABLET(vdev);

    /* reset the counters */
    qemu_mutex_lock(&vt->mutex);
    event_queue_cnt = event_ringbuf_cnt = 0;
    memset(_events_buf, 0x00,
           sizeof(TabletEventEntry) * MAX_TABLET_EVENT_CNT);
    QTAILQ_INIT(&events_queue);
    vt->avail = false;
    qemu_mutex_unlock(&vt->mutex);

    INFO("reset tablet device\n");
}

static void virtio_tablet_class_init(ObjectClass *klass, void *data)
{
    VirtioDeviceClass *vdc = VIRTIO_DEVICE_CLASS(klass);
    vdc->unrealize = virtio_tablet_device_unrealize;
    vdc->realize = virtio_tablet_device_realize;
    vdc->reset = virtio_tablet_device_reset;
    vdc->get_features = virtio_tablet_get_features;
}

static const TypeInfo virtio_tablet_info = {
    .name = TYPE_VIRTIO_MARU_TABLET,
    .parent = TYPE_VIRTIO_DEVICE,
    .instance_size = sizeof(VirtIOTablet),
    .class_init = virtio_tablet_class_init,
};

static void virtio_register_types(void)
{
    type_register_static(&virtio_tablet_info);
}

type_init(virtio_register_types)
