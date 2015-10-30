/*
 * Maru Virtio Tablet Device
 *
 * Copyright (c) 2015 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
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

#include <pthread.h>
#include "emul_state.h"
#include "maru_virtio_tablet.h"
#include "hw/maru_device_ids.h"
#include "debug_ch.h"

MULTI_DEBUG_CHANNEL(qemu, tablet);

#define DEVICE_NAME "virtio-tablet"
#define MAX_BUF_COUNT 256
static int vqidx;
/*
 * Tablet event queue
 */
typedef struct TabletEventEntry {
    unsigned int index;
    EmulTabletEvent tablet;

    QTAILQ_ENTRY(TabletEventEntry) node;
} TabletEventEntry;

/* the maximum number of Tablet event that can be put into a queue */
#define MAX_TABLET_EVENT_CNT 256

static TabletEventEntry _events_buf[MAX_TABLET_EVENT_CNT];
static QTAILQ_HEAD(, TabletEventEntry) events_queue =
    QTAILQ_HEAD_INITIALIZER(events_queue);

static unsigned int event_ringbuf_cnt; /* _events_buf */
static unsigned int event_queue_cnt; /* events_queue */

/*
 * VirtQueueElement queue
 */
typedef struct ElementEntry {
    unsigned int el_index;
    unsigned int sg_index;
    VirtQueueElement elem;

    QTAILQ_ENTRY(ElementEntry) node;
} ElementEntry;

static QTAILQ_HEAD(, ElementEntry) elem_queue =
    QTAILQ_HEAD_INITIALIZER(elem_queue);

static unsigned int elem_ringbuf_cnt; /* _elem_buf */
static unsigned int elem_queue_cnt; /* elem_queue */

VirtIOTablet *vtk;
VirtQueueElement elem_vtk;

/* lock for between communication thread and IO thread */
static pthread_mutex_t event_mutex = PTHREAD_MUTEX_INITIALIZER;

void maru_tablet_event(int event_type, int x, int y, int btn, int btn_status)
{
    TabletEventEntry *entry = NULL;

    if (!vtk) {
        INFO("Tablet device can not be used.\n");
        return;
    }

    if (unlikely(event_queue_cnt >= MAX_TABLET_EVENT_CNT)) {
        INFO("full tablet event queue, lose event\n", event_queue_cnt);

        qemu_bh_schedule(vtk->bh);
        return;
    }

    entry = &(_events_buf[event_ringbuf_cnt % MAX_TABLET_EVENT_CNT]);

    /* tablet event is copied into the queue */
    entry->tablet.x = x;
    entry->tablet.y = y;
    entry->tablet.btn = btn;
    entry->tablet.btn_status = btn_status;
    entry->tablet.event_type = event_type;

    pthread_mutex_lock(&event_mutex);

    event_ringbuf_cnt++;

    /* 1 ~ */
    entry->index = ++event_queue_cnt;

    QTAILQ_INSERT_TAIL(&events_queue, entry, node);

    pthread_mutex_unlock(&event_mutex);

    /* call maru_virtio_tablet_notify */
    qemu_bh_schedule(vtk->bh);

    TRACE("tablet event (%d) : x=%d, y=%d, btn=%d, btn_status=%d, event_type=%d\n",
        entry->index, entry->tablet.x, entry->tablet.y, entry->tablet.btn,
        entry->tablet.btn_status, entry->tablet.event_type);
}

static void maru_virtio_tablet_handle(VirtIODevice *vdev, VirtQueue *vq)
{
    int virt_sg_index = 0;

    TRACE("maru_virtio_tablet_handle\n");

    if (unlikely(virtio_queue_empty(vtk->vq))) {
        TRACE("virtqueue is empty\n");
        return;
    }
    /* Get a queue buffer which is written by guest side. */
    do {
        virt_sg_index = virtqueue_pop(vq, &elem_vtk);
    } while (virt_sg_index < MAX_BUF_COUNT);
}

void maru_virtio_tablet_notify(void)
{
    TabletEventEntry *event_entry = NULL;

    TRACE("maru_virtio_tablet_notify\n");

    if (unlikely(!virtio_queue_ready(vtk->vq))) {
        ERR("virtio queue is not ready\n");
        return;
    }

    while (true) {
        if (event_queue_cnt == 0) {
            TRACE("no event\n");
            break;
        }

        /* get tablet event from host queue */
        event_entry = QTAILQ_FIRST(&events_queue);

        /* copy event into virtio buffer */
        memcpy(elem_vtk.in_sg[vqidx++].iov_base, &(event_entry->tablet),
                sizeof(EmulTabletEvent));
        if (vqidx == MAX_BUF_COUNT) {
            vqidx = 0;
        }

        virtqueue_push(vtk->vq, &elem_vtk, sizeof(EmulTabletEvent));
        virtio_notify(&vtk->vdev, vtk->vq);

        pthread_mutex_lock(&event_mutex);

        /* remove host event */
        QTAILQ_REMOVE(&events_queue, event_entry, node);
        event_queue_cnt--;

        pthread_mutex_unlock(&event_mutex);
    }
}

static uint64_t virtio_tablet_get_features(
        VirtIODevice *vdev, uint64_t request_features, Error **errp)
{
    return request_features;
}

static void maru_tablet_bh(void *opaque)
{
    maru_virtio_tablet_notify();
}

static void virtio_tablet_device_realize(DeviceState *dev, Error **errp)
{
    INFO("initialize the tablet device\n");
    VirtIODevice *vdev = VIRTIO_DEVICE(dev);
    vtk = VIRTIO_MARU_TABLET(dev);

    if (vdev == NULL) {
        ERR("failed to initialize the tablet device\n");
        return;
    }

    virtio_init(vdev, TYPE_VIRTIO_MARU_TABLET, VIRTIO_ID_MARU_TABLET, 0);

    vtk->vq = virtio_add_queue(vdev, MAX_BUF_COUNT, maru_virtio_tablet_handle);

    vtk->qdev = dev;

    /* reset the counters */
    pthread_mutex_lock(&event_mutex);
    event_queue_cnt = event_ringbuf_cnt = 0;
    pthread_mutex_unlock(&event_mutex);

    elem_queue_cnt = elem_ringbuf_cnt = 0;

    /* bottom-half */
    vtk->bh = qemu_bh_new(maru_tablet_bh, vtk);
}

static void virtio_tablet_device_unrealize(DeviceState *dev, Error **errp)
{
    VirtIODevice *vdev = VIRTIO_DEVICE(dev);

    INFO("exit the tablet device\n");

    if (vtk->bh) {
        qemu_bh_delete(vtk->bh);
    }

    virtio_cleanup(vdev);

    pthread_mutex_destroy(&event_mutex);
}

static void virtio_tablet_device_reset(VirtIODevice *vdev)
{
    INFO("reset tablet device\n");
    vqidx = 0;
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
