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

#include "vigs_offscreen_server.h"
#include "vigs_backend.h"
#include "vigs_log.h"
#include "work_queue.h"

struct vigs_display_work_item
{
    struct work_queue_item base;

    struct vigs_server *server;
};

static void vigs_offscreen_server_display_work(struct work_queue_item *wq_item)
{
    struct vigs_display_work_item *item = (struct vigs_display_work_item*)wq_item;
    struct vigs_server *server = item->server;
    int index = (&server->capture_buffers[0] == server->captured) ? 1 : 0;

    vigs_server_finish_update_display(
        server, server->backend->display(server->backend,
                                         server->capture_buffers[index].data));

    g_free(item);
}

static bool vigs_offscreen_server_begin_update(struct vigs_server *server,
                                               bool is_capturing,
                                               bool force)
{
    return vigs_server_process_captured(server, force);
}

static void vigs_offscreen_server_finish_update(struct vigs_server *server,
                                                bool composited,
                                                bool dirty)
{
    if (dirty) {
        vigs_server_finish_update_display(server, true);
    } else if (composited) {
        struct vigs_offscreen_server *offscreen_server =
            (struct vigs_offscreen_server*)server;

        struct vigs_display_work_item *item;

        item = g_malloc(sizeof(*item));

        work_queue_item_init(&item->base, &vigs_offscreen_server_display_work);

        item->server = server;

        work_queue_add_item(offscreen_server->display_queue, &item->base);
    } else {
        vigs_server_finish_update_display(server, false);
    }
}

static bool vigs_offscreen_server_display(struct vigs_server *server,
                                          bool *displayed)
{
    *displayed = false;
    return false;
}

static bool vigs_offscreen_server_capture(struct vigs_server *server,
                                          struct vigs_surface *sfc,
                                          void *pixels)
{
    if (server->captured && server->captured->data) {
        memcpy(pixels,
               server->captured->data,
               sfc->stride * sfc->ws_sfc->height);

        return true;
    }

    return false;
}

static void vigs_offscreen_server_destroy(struct vigs_server *server)
{
    struct vigs_offscreen_server *offscreen_server =
        (struct vigs_offscreen_server*)server;

    if (!offscreen_server->display_sync) {
        work_queue_destroy(offscreen_server->display_queue);
    }

    vigs_server_cleanup(server);

    g_free(server);
}

struct vigs_server *vigs_offscreen_server_create(uint8_t *vram_ptr,
                                                 uint8_t *ram_ptr,
                                                 struct vigs_display_ops *display_ops,
                                                 struct vigs_capture_ops *capture_ops,
                                                 void *display_user_data,
                                                 struct vigs_backend *backend,
                                                 struct work_queue *render_queue)
{
    const char *sync = getenv("VIGS_SYNC_READ_PIXELS");
    struct vigs_offscreen_server *server = NULL;

    server = g_malloc0(sizeof(*server));

    if (!vigs_server_init(&server->base, vram_ptr, ram_ptr,
                          display_ops, capture_ops, display_user_data,
                          backend, render_queue)) {
        g_free(server);
        return NULL;
    }

    server->display_sync = sync ? !!atoi(sync) : false;
    server->display_queue = server->display_sync ?
                                render_queue :
                                work_queue_create("display_queue");

    VIGS_LOG_INFO("VIGS_SYNC_READ_PIXELS: %d", server->display_sync);

    server->base.begin_update = &vigs_offscreen_server_begin_update;
    server->base.finish_update = &vigs_offscreen_server_finish_update;
    server->base.display = &vigs_offscreen_server_display;
    server->base.capture = &vigs_offscreen_server_capture;
    server->base.destroy = &vigs_offscreen_server_destroy;

    return &server->base;
}
