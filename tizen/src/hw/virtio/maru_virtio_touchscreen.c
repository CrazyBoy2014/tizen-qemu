/*
 * Maru Virtio Touchscreen Device
 *
 * Copyright (c) 2011 - 2016 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  SeokYeon Hwang <syeon.hwang@samsung.com>
 *  GiWoong Kim <giwoong.kim@samsung.com>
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
#include "maru_virtio_touchscreen.h"
#include "hw/maru_device_ids.h"

#include "debug_ch.h"

DECLARE_DEBUG_CHANNEL(tsp);


#define DEVICE_NAME "virtio-touchscreen"
#define VIRTIO_MARU_TOUCHSCREEN(obj) \
        OBJECT_CHECK(VirtIOTouchscreen, (obj), TYPE_VIRTIO_MARU_TOUCHSCREEN)

#define TOUCHSCREEN_OPTION_NAME "max_point"
#define MAX_EVENT_CNT 256

/* This structure must match the kernel definitions */
typedef struct EmulTouchEvent {
    uint16_t x, y, z;
    uint8_t state;
} EmulTouchEvent;


/*
 * touch event queue
 */
typedef struct TouchEventEntry {
    EmulTouchEvent event;

    QTAILQ_ENTRY(TouchEventEntry) node;
} TouchEventEntry;

static TouchEventEntry events_buf[MAX_EVENT_CNT];
static QTAILQ_HEAD(, TouchEventEntry) events_queue =
    QTAILQ_HEAD_INITIALIZER(events_queue);

static VirtIOTouchscreen *ts;

bool virtio_touchscreen_ready(void)
{
    if (ts == NULL) {
        return false;
    }

    return virtio_queue_ready(ts->vq) != 0;
}

int virtio_touchscreen_get_max_touch_point(void)
{
    if (ts) {
        return ts->max_finger;
    } else {
        return 1;
    }
}

void virtio_touchscreen_event(int x, int y, int z, int buttons_state)
{
    TouchEventEntry *entry = NULL;

    if (unlikely(!virtio_queue_ready(ts->vq))) {
        LOG_INFO("virtqueue is not ready, dropping event.\n");
        return;
    }

    ++(ts->event_cnt);

    if ((ts->avail_buf_cnt)-- == 0) {
        LOG_SEVERE("event queue is not available, dropping event.\n");
        ++(ts->avail_buf_cnt);
        return;
    }

    entry = &(events_buf[ts->event_cnt % MAX_EVENT_CNT]);

    /* mouse event is copied into the queue */
    entry->event.x = x;
    entry->event.y = y;
    entry->event.z = z;
    entry->event.state = buttons_state;

    qemu_mutex_lock(&ts->event_mutex);

    QTAILQ_INSERT_TAIL(&events_queue, entry, node);

    qemu_mutex_unlock(&ts->event_mutex);

    /* call maru_virtio_touchscreen_send */
    qemu_bh_schedule(ts->bh);

    LOG_TRACE("touch event: x=%d, y=%d, z=%d, state=%d\n",
        entry->event.x, entry->event.y,
        entry->event.z, entry->event.state);
}

static void maru_virtio_touchscreen_handle(VirtIODevice *vdev, VirtQueue *vq)
{
    // do nothing
}

static void maru_virtio_touchscreen_send(void *opaque)
{
    VirtIOTouchscreen *ts = (VirtIOTouchscreen *)opaque;
    TouchEventEntry *entry = NULL;
    int len = 0;

    LOG_TRACE("%s\n", __func__);

    qemu_mutex_lock(&ts->event_mutex);
    QTAILQ_FOREACH(entry, &events_queue, node) {
        VirtQueueElement *element;
        EmulTouchEvent *event = &entry->event;

        element = virtqueue_pop(ts->vq, sizeof(VirtQueueElement));
        if (element) {
            len = iov_from_buf(element->in_sg, element->in_num,
                    0, event, sizeof(EmulTouchEvent));
            virtqueue_push(ts->vq, element, len);
        } else {
            ERR("virtqueue is not available, dropping event.\n");
            break;
        }

        ++(ts->avail_buf_cnt);
    }
    QTAILQ_INIT(&events_queue);
    qemu_mutex_unlock(&ts->event_mutex);

    virtio_notify(VIRTIO_DEVICE(ts), ts->vq);
}

static void virtio_touchscreen_get_config(
    VirtIODevice *vdev, uint8_t *config_data)
{
    int max_trkid = 10;

    LOG_TRACE("%s\n", __func__);

    max_trkid = ts->max_finger;
    memcpy(config_data, &max_trkid, 4);
}

static void virtio_touchscreen_set_config(
    VirtIODevice *vdev, const uint8_t *config_data)
{
    /* do nothing */
}

static uint64_t virtio_touchscreen_get_features(
        VirtIODevice *vdev, uint64_t request_features, Error **errp)
{
    /* do nothing */

    return request_features;
}

static void maru_touchscreen_bh(void *opaque)
{
    maru_virtio_touchscreen_send(opaque);
}

static void virtio_touchscreen_device_realize(DeviceState *dev, Error **errp)
{
    VirtIODevice *vdev = VIRTIO_DEVICE(dev);
    ts = VIRTIO_MARU_TOUCHSCREEN(dev);

    LOG_INFO("%s: %d\n", __func__, ts->max_finger);

    virtio_init(vdev, DEVICE_NAME, VIRTIO_ID_MARU_TOUCHSCREEN, 4);

    // TODO: reduce size
    ts->vq = virtio_add_queue(&ts->vdev, 64, maru_virtio_touchscreen_handle);
    ts->qdev = dev;

    /* bottom halves */
    ts->bh = qemu_bh_new(maru_touchscreen_bh, ts);

    qemu_mutex_init(&ts->event_mutex);
}

static void virtio_touchscreen_device_unrealize(DeviceState *dev, Error **errp)
{
    VirtIODevice *vdev = VIRTIO_DEVICE(dev);
    VirtIOTouchscreen *ts = VIRTIO_MARU_TOUCHSCREEN(vdev);

    LOG_INFO("%s\n", __func__);

    if (ts->bh) {
        qemu_bh_delete(ts->bh);
    }

    qemu_mutex_destroy(&ts->event_mutex);

    virtio_cleanup(vdev);
}

static Property virtio_touchscreen_properties[] = {
    DEFINE_PROP_UINT32(TOUCHSCREEN_OPTION_NAME,
        VirtIOTouchscreen, max_finger, DEFAULT_MAX_FINGER),
    DEFINE_PROP_END_OF_LIST(),
};

static void virtio_touchscreen_device_reset(VirtIODevice *vdev)
{
    VirtIOTouchscreen *ts = VIRTIO_MARU_TOUCHSCREEN(vdev);

    LOG_INFO("%s\n", __func__);

    qemu_mutex_lock(&ts->event_mutex);
    /* reset the counters */
    ts->event_cnt = 0;
    ts->avail_buf_cnt = MAX_EVENT_CNT;

    /* reset queue */
    QTAILQ_INIT(&events_queue);
    qemu_mutex_unlock(&ts->event_mutex);
}

static void virtio_touchscreen_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    VirtioDeviceClass *vdc = VIRTIO_DEVICE_CLASS(klass);

    dc->props = virtio_touchscreen_properties;
    vdc->realize = virtio_touchscreen_device_realize;
    vdc->unrealize = virtio_touchscreen_device_unrealize;
    vdc->reset = virtio_touchscreen_device_reset;
    vdc->get_config = virtio_touchscreen_get_config;
    vdc->set_config = virtio_touchscreen_set_config;
    vdc->get_features = virtio_touchscreen_get_features;
}

static const TypeInfo virtio_touchscreen_info = {
    .name = TYPE_VIRTIO_MARU_TOUCHSCREEN,
    .parent = TYPE_VIRTIO_DEVICE,
    .instance_size = sizeof(VirtIOTouchscreen),
    .class_init = virtio_touchscreen_class_init,
};

static void virtio_register_types(void)
{
    type_register_static(&virtio_touchscreen_info);
}

type_init(virtio_register_types)
