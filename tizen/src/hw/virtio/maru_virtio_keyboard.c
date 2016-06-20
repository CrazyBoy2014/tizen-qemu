/*
 * Virtio Keyboard Device
 *
 * Copyright (c) 2011 - 2016 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  SeokYeon Hwang <syeon.hwang@samsung.com>
 *  SungMin Ha <sungmin82.ha@samsung.com>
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
#include "maru_virtio_keyboard.h"

#include "debug_ch.h"

MULTI_DEBUG_CHANNEL(qemu, keyboard);

#define VIRTIO_MARU_KEYBOARD(obj) \
        OBJECT_CHECK(VirtIOKeyboard, (obj), TYPE_VIRTIO_MARU_KEYBOARD)

#define MAX_EVENT_CNT 256

typedef struct EmulKbdEvent {
    uint16_t code;
    uint16_t type;
} EmulKbdEvent;

typedef struct VirtIOKbdList {
    VirtIOKeyboard *vkbd;
    struct VirtIOKbdList *next;
} VirtIOKbdList;

static VirtIOKbdList *head = NULL;
static VirtIOKbdList *curr = NULL;


typedef struct KeyboardEventEntry {
    EmulKbdEvent event;

    QTAILQ_ENTRY(KeyboardEventEntry) node;
} KeyboardEventEntry;

static KeyboardEventEntry events_buf[MAX_EVENT_CNT];
static QTAILQ_HEAD(, KeyboardEventEntry) events_queue =
    QTAILQ_HEAD_INITIALIZER(events_queue);


void virtio_keyboard_event(int keycode)
{
    KeyboardEventEntry *entry = NULL;
    VirtIOKeyboard *vkbd;
    EmulKbdEvent *kbdevt;

    if (unlikely(!curr || !(vkbd = curr->vkbd))) {
        LOG_TRACE("The keyboard device is not realized.\n");
        return;
    }

    if (unlikely(!virtio_queue_ready(vkbd->vq))) {
        LOG_INFO("virtqueue is not ready, dropping event.\n");
        return;
    }

    ++(vkbd->event_cnt);

    if ((vkbd->avail_buf_cnt)-- == 0) {
        LOG_SEVERE("event queue is not available, dropping event.\n");
        ++(vkbd->avail_buf_cnt);
        return;
    }

    entry = &(events_buf[vkbd->event_cnt % MAX_EVENT_CNT]);
    kbdevt = &entry->event;

    if (keycode < 0xe0) {
        if (vkbd->extension_key) {
            switch (keycode & 0x7f) {
            case 28:    /* KP_Enter */
                kbdevt->code = 96;
                break;
            case 29:    /* Right Ctrl */
                kbdevt->code = 97;
                break;
            case 56:    /* Right Alt */
                kbdevt->code = 100;
                break;
            case 71:    /* Home */
                kbdevt->code = 102;
                break;
            case 72:    /* Up */
                kbdevt->code = 103;
                break;
            case 73:    /* Page Up */
                kbdevt->code = 104;
                break;
            case 75:    /* Left */
                kbdevt->code = 105;
                break;
            case 77:    /* Right */
                kbdevt->code = 106;
                break;
            case 79:    /* End */
                kbdevt->code = 107;
                break;
            case 80:    /* Down */
                kbdevt->code = 108;
                break;
            case 81:    /* Page Down */
                kbdevt->code = 109;
                break;
            case 82:    /* Insert */
                kbdevt->code = 110;
                break;
            case 83:    /* Delete */
                kbdevt->code = 111;
                break;
            default:
                WARN("There is no keymap for this keycode %d.\n", keycode);
            }
            vkbd->extension_key = 0;
        } else {
            kbdevt->code = keycode & 0x7f;
        }

        if (!(keycode & 0x80)) {
            kbdevt->type = 1;    /* KEY_PRESSED */
        } else {
            kbdevt->type = 0;    /* KEY_RELEASED */
        }
    } else {
        TRACE("Extension key.\n");
        kbdevt->code = keycode;
        vkbd->extension_key = 1;
    }

    qemu_mutex_lock(&vkbd->event_mutex);

    QTAILQ_INSERT_TAIL(&events_queue, entry, node);

    qemu_mutex_unlock(&vkbd->event_mutex);

    qemu_bh_schedule(vkbd->bh);
}

static VirtIOKbdList* create_list(VirtIOKeyboard *vkbd)
{
    VirtIOKbdList *ptr = (VirtIOKbdList*)malloc(sizeof(VirtIOKbdList));
    if (ptr == NULL) {
        ERR("Node creation failed\n");
        return NULL;
    }

    ptr->vkbd = vkbd;
    ptr->next = NULL;

    head = curr = ptr;
    return ptr;
}

static VirtIOKbdList* add_to_list(VirtIOKeyboard *vkbd, bool add_to_end)
{
    if (head == NULL) {
        return (create_list(vkbd));
    }

    VirtIOKbdList *ptr = (VirtIOKbdList*)malloc(sizeof(VirtIOKbdList));
    if (ptr == NULL) {
        ERR("Node creation failed\n");
        return NULL;
    }

    ptr->vkbd = vkbd;
    ptr->next = NULL;

    if (add_to_end) {
        curr->next = ptr;
        curr = ptr;
    } else {
        ptr->next = head;
        head = ptr;
    }

    return ptr;
}

static VirtIOKbdList* search_in_list(VirtIOKeyboard *vkbd, VirtIOKbdList **prev)
{
    VirtIOKbdList *ptr = head;
    VirtIOKbdList *tmp = NULL;
    bool found = false;

    while (ptr != NULL) {
        if (ptr->vkbd == vkbd) {
            found = true;
            break;
        } else {
            tmp = ptr;
            ptr = ptr->next;
        }
    }

    if (true == found) {
        if (prev) {
            *prev = tmp;
        }
        return ptr;
    } else {
        return NULL;
    }
}

static int delete_from_list(VirtIOKeyboard *vkbd)
{
    VirtIOKbdList *prev = NULL;
    VirtIOKbdList *del = NULL;

    del = search_in_list(vkbd, &prev);
    if (del == NULL) {
        return -1;
    } else {
        if (prev != NULL) {
            prev->next = del->next;
        }

        if (del == curr) {
            curr = prev;
        } else if (del == head) {
            head = del->next;
        }
    }

    free(del);
    del = NULL;

    return 0;
}

static void virtio_keyboard_handle(VirtIODevice *vdev, VirtQueue *vq)
{
    // nothing to do
}

static void virtio_keyboard_send(void *opaque)
{
    VirtIOKeyboard *vkbd = (VirtIOKeyboard *)opaque;
    KeyboardEventEntry *entry = NULL;
    int len = 0;

    LOG_TRACE("%s\n", __func__);

    qemu_mutex_lock(&vkbd->event_mutex);
    QTAILQ_FOREACH(entry, &events_queue, node) {
        VirtQueueElement *element;
        EmulKbdEvent *event = &entry->event;

        element = virtqueue_pop(vkbd->vq, sizeof(VirtQueueElement));
        if (element) {
            len = iov_from_buf(element->in_sg, element->in_num,
                    0, event, sizeof(EmulKbdEvent));
            virtqueue_push(vkbd->vq, element, len);
        } else {
            ERR("virtqueue is not available, dropping event.\n");
            break;
        }

        ++(vkbd->avail_buf_cnt);
    }
    QTAILQ_INIT(&events_queue);
    qemu_mutex_unlock(&vkbd->event_mutex);

    virtio_notify(VIRTIO_DEVICE(vkbd), vkbd->vq);
}

static uint64_t virtio_keyboard_get_features(VirtIODevice *vdev,
        uint64_t request_feature, Error **errp)
{
    TRACE("virtio_keyboard_get_features.\n");
    return 0;
}

static void virtio_keyboard_bh(void *opaque)
{
    virtio_keyboard_send(opaque);
}

static void virtio_keyboard_device_realize(DeviceState *dev, Error **errp)
{
    VirtIODevice *vdev = VIRTIO_DEVICE(dev);
    VirtIOKeyboard *vkbd = VIRTIO_MARU_KEYBOARD(vdev);

    INFO("initialize virtio-keyboard device\n");

    if (vdev == NULL) {
        ERR("failed to initialize virtio-keyboard device\n");
        return;
    }

    virtio_init(vdev, TYPE_VIRTIO_MARU_KEYBOARD, VIRTIO_ID_MARU_KEYBOARD, 0);

    vkbd->extension_key = 0;

    vkbd->vq = virtio_add_queue(vdev, 128, virtio_keyboard_handle);
    vkbd->qdev = dev;

    /* bottom half */
    vkbd->bh = qemu_bh_new(virtio_keyboard_bh, vkbd);

    if (curr == NULL) {
        create_list(vkbd);
    } else {
        add_to_list(vkbd, true);
    }

    qemu_mutex_init(&vkbd->event_mutex);
}

static void virtio_keyboard_device_unrealize(DeviceState *dev, Error **errp)
{
    VirtIODevice *vdev = VIRTIO_DEVICE(dev);
    VirtIOKeyboard *vkbd = (VirtIOKeyboard *)vdev;

    if (delete_from_list(vkbd) != 0) {
        ERR("not exist vkbd ptr!\n");
    }

    INFO("destroy device\n");

    if (vkbd->bh) {
        qemu_bh_delete(vkbd->bh);
    }

    qemu_mutex_destroy(&vkbd->event_mutex);

    virtio_cleanup(vdev);
}

static void virtio_keyboard_device_reset(VirtIODevice *vdev)
{
    VirtIOKeyboard *vkbd = (VirtIOKeyboard *)vdev;

    INFO("reset keyboard device\n");

    qemu_mutex_lock(&vkbd->event_mutex);
    vkbd->event_cnt = 0;
    vkbd->avail_buf_cnt = MAX_EVENT_CNT;

    QTAILQ_INIT(&events_queue);
    qemu_mutex_unlock(&vkbd->event_mutex);
}

static void virtio_keyboard_class_init(ObjectClass *klass, void *data)
{
    VirtioDeviceClass *vdc = VIRTIO_DEVICE_CLASS(klass);
    vdc->unrealize = virtio_keyboard_device_unrealize;
    vdc->realize = virtio_keyboard_device_realize;
    vdc->reset = virtio_keyboard_device_reset;
    vdc->get_features = virtio_keyboard_get_features;
}

static const TypeInfo virtio_keyboard_info = {
    .name = TYPE_VIRTIO_MARU_KEYBOARD,
    .parent = TYPE_VIRTIO_DEVICE,
    .instance_size = sizeof(VirtIOKeyboard),
    .class_init = virtio_keyboard_class_init,
};

static void virtio_register_types(void)
{
    type_register_static(&virtio_keyboard_info);
}

type_init(virtio_register_types)

