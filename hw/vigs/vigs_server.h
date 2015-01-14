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

#ifndef _QEMU_VIGS_SERVER_H
#define _QEMU_VIGS_SERVER_H

#include "vigs_types.h"
#include "vigs_plane.h"
#include "winsys.h"
#include <glib.h>

struct vigs_comm;
struct vigs_backend;
struct work_queue;

struct vigs_display_ops
{
    /*
     * These are only called from 'vigs_server_update_display'.
     * @{
     */

    void (*resize)(void */*user_data*/,
                   uint32_t /*width*/,
                   uint32_t /*height*/);

    uint32_t (*get_stride)(void */*user_data*/);

    /*
     * Returns display's bytes-per-pixel.
     */
    uint32_t (*get_bpp)(void */*user_data*/);

    uint8_t *(*get_data)(void */*user_data*/);

    /*
     * @}
     */

    void (*fence_ack)(void */*user_data*/,
                      uint32_t /*fence_seq*/);
};

struct vigs_capture_ops
{
    void (*register_listener)(void */*listener*/,
                              void (*handler)(void */*listener*/));
    void (*unregister_listener)(void */*listener*/);
    void (*process_captured)(bool /*captured*/,
                             void */*pixels*/,
                             uint32_t /*width*/,
                             uint32_t /*height*/);
};

struct vigs_server
{
    struct winsys_interface wsi;

    uint8_t *vram_ptr;

    struct vigs_display_ops *display_ops;
    struct vigs_capture_ops *capture_ops;

    void *display_user_data;

    struct vigs_backend *backend;

    struct work_queue *render_queue;

    struct work_queue *capture_queue;

    struct vigs_comm *comm;

    /*
     * The following can be modified during
     * server operation.
     * @{
     */

    bool initialized;

    GHashTable *surfaces;

    struct vigs_surface *root_sfc;

    struct vigs_plane planes[VIGS_MAX_PLANES];

    QemuMutex capture_mutex;

    bool is_capturing;

    uint32_t capture_fence_seq;

    struct
    {
        uint8_t *data;
        uint32_t width;
        uint32_t height;
        uint32_t stride;
        vigsp_surface_format format;
        bool dirty;
    } capture_buffers[3], *captured;

    /*
     * @}
     */

    bool (*begin_update)(struct vigs_server */*server*/,
                         bool /*is_capturing*/,
                         bool /*force*/);

    void (*finish_update)(struct vigs_server */*server*/,
                          bool /*composited*/,
                          bool /*dirty*/);

    bool (*display)(struct vigs_server */*server*/, bool */*displayed*/);

    bool (*capture)(struct vigs_server */*server*/,
                    struct vigs_surface */*sfc*/,
                    void */*pixels*/);

    void (*destroy)(struct vigs_server */*server*/);
};

bool vigs_server_init(struct vigs_server *server,
                      uint8_t *vram_ptr,
                      uint8_t *ram_ptr,
                      struct vigs_display_ops *display_ops,
                      struct vigs_capture_ops *capture_ops,
                      void *display_user_data,
                      struct vigs_backend *backend,
                      struct work_queue *render_queue);

void vigs_server_cleanup(struct vigs_server *server);

void vigs_server_reset(struct vigs_server *server);

void vigs_server_dispatch(struct vigs_server *server,
                          uint32_t ram_offset);

bool vigs_server_update_display(struct vigs_server *server, int invalidate_cnt);

bool vigs_server_display(struct vigs_server *server, bool *displayed);

void *vigs_server_get_capture_buffer(struct vigs_server *server,
                                     struct vigs_surface *sfc);

/*
 * For internal use only.
 * @{
 */

bool vigs_server_process_captured(struct vigs_server *server, bool force);

void vigs_server_finish_update_display(struct vigs_server *server, bool dirty);

/*
 * @}
 */

#endif
