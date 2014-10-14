/*
 * vigs
 *
 * Copyright (c) 2000 - 2013 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Stanislav Vorobiov <s.vorobiov@samsung.com>
 * Jinhyung Jo <jinhyung.jo@samsung.com>
 * YeongKyoon Lee <yeongkyoon.lee@samsung.com>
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

#ifndef _QEMU_VIGS_ONSCREEN_SERVER_H
#define _QEMU_VIGS_ONSCREEN_SERVER_H

#include "vigs_server.h"

struct vigs_onscreen_server_capture_ops
{
    void (*register_listener)(void */*listener*/,
                              void (*handler)(void */*listener*/));
    void (*unregister_listener)(void */*listener*/);
    void (*process_captured)(bool /*captured*/,
                             void */*pixels*/,
                             uint32_t /*width*/,
                             uint32_t /*height*/);
};

struct vigs_onscreen_server
{
    struct vigs_server base;

    QemuMutex mutex;
    QemuCond cond;
    bool updated;
    bool composited;
    bool dirty;

    int invalidate_cnt;

    struct vigs_onscreen_server_capture_ops *capture_ops;
    struct work_queue *capture_queue;
};

struct vigs_server *vigs_onscreen_server_create(uint8_t *vram_ptr,
                                                uint8_t *ram_ptr,
                                                struct vigs_display_ops *display_ops,
                                                void *display_user_data,
                                                struct vigs_onscreen_server_capture_ops *capture_ops,
                                                struct vigs_backend *backend,
                                                struct work_queue *render_queue);

#endif
