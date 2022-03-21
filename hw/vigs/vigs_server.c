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

#include "vigs_server.h"
#include "vigs_log.h"
#include "vigs_comm.h"
#include "vigs_backend.h"
#include "vigs_surface.h"
#include "vigs_utils.h"
#include "work_queue.h"
#include "hw/pci/maru_brightness.h"

struct vigs_server_work_item
{
    struct work_queue_item base;

    struct vigs_server *server;
};

struct vigs_server_set_root_surface_work_item
{
    struct work_queue_item base;

    struct vigs_server *server;

    vigsp_surface_id id;
    bool scanout;
    vigsp_offset offset;
};

static void vigs_server_surface_destroy_func(gpointer data)
{
    struct vigs_surface *sfc = data;

    sfc->destroy(sfc);
}

static void vigs_server_unuse_surface(struct vigs_server *server,
                                      struct vigs_surface *sfc)
{
    int i;

    /*
     * If it was root surface then root surface is now NULL.
     */

    if (server->root_sfc == sfc) {
        vigs_surface_set_scanout(server->root_sfc, NULL);
        server->root_sfc = NULL;
    }

    /*
     * If it was attached to a plane then detach it.
     */
    for (i = 0; i < VIGS_MAX_PLANES; ++i) {
        vigs_plane_detach_surface(&server->planes[i], sfc);
    }
}

static struct winsys_surface
    *vigs_server_acquire_surface(struct winsys_interface *wsi,
                                 winsys_id id)
{
    struct vigs_server *server =
        container_of(wsi, struct vigs_server, wsi);
    struct vigs_surface *res;

    res = g_hash_table_lookup(server->surfaces, GUINT_TO_POINTER(id));

    if (!res) {
        return NULL;
    }

    res->ws_sfc->acquire(res->ws_sfc);

    return res->ws_sfc;
}

static void vigs_server_fence_ack(struct winsys_interface *wsi,
                                  uint32_t fence_seq)
{
    struct vigs_server *server =
        container_of(wsi, struct vigs_server, wsi);

    if (fence_seq) {
        server->display_ops->fence_ack(server->display_user_data, fence_seq);
    }
}

static void vigs_server_dispatch_batch_start(void *user_data)
{
    struct vigs_server *server = user_data;

    server->backend->batch_start(server->backend);
}

static void vigs_server_dispatch_create_surface(void *user_data,
                                                uint32_t width,
                                                uint32_t height,
                                                uint32_t stride,
                                                vigsp_surface_format format,
                                                vigsp_surface_id id)
{
    struct vigs_server *server = user_data;
    struct vigs_surface *sfc;

    if (!server->initialized) {
        VIGS_LOG_ERROR("not initialized");
        return;
    }

    sfc = server->backend->create_surface(server->backend,
                                          width,
                                          height,
                                          stride,
                                          format,
                                          id);

    if (!sfc) {
        return;
    }

    if (g_hash_table_lookup(server->surfaces, GUINT_TO_POINTER(sfc->id))) {
        VIGS_LOG_CRITICAL("surface %u already exists", sfc->id);
        assert(false);
        sfc->destroy(sfc);
        return;
    }

    g_hash_table_insert(server->surfaces, GUINT_TO_POINTER(sfc->id), sfc);

    VIGS_LOG_TRACE("num_surfaces = %u", g_hash_table_size(server->surfaces));
}

static void vigs_server_dispatch_destroy_surface(void *user_data,
                                                 vigsp_surface_id id)
{
    struct vigs_server *server = user_data;
    struct vigs_surface *sfc;

    if (!server->initialized) {
        VIGS_LOG_ERROR("not initialized");
        return;
    }

    sfc = g_hash_table_lookup(server->surfaces, GUINT_TO_POINTER(id));

    if (!sfc) {
        VIGS_LOG_ERROR("surface %u not found", id);
        return;
    }

    vigs_server_unuse_surface(server, sfc);

    g_hash_table_remove(server->surfaces, GUINT_TO_POINTER(id));

    VIGS_LOG_TRACE("num_surfaces = %u", g_hash_table_size(server->surfaces));
}

static void vigs_server_dispatch_update_vram(void *user_data,
                                             vigsp_surface_id sfc_id,
                                             vigsp_offset offset)
{
    struct vigs_server *server = user_data;
    struct vigs_surface *vigs_sfc;

    if (!server->initialized) {
        VIGS_LOG_ERROR("not initialized");
        return;
    }

    vigs_sfc = g_hash_table_lookup(server->surfaces, GUINT_TO_POINTER(sfc_id));

    if (!vigs_sfc) {
        VIGS_LOG_ERROR("surface %u not found", sfc_id);
        return;
    }

    vigs_sfc->read_pixels(vigs_sfc,
                          server->vram_ptr + offset);

    if (vigs_sfc->ptr) {
        vigs_sfc->is_dirty = false;
    }
}

static void vigs_server_dispatch_update_gpu(void *user_data,
                                            vigsp_surface_id sfc_id,
                                            vigsp_offset offset,
                                            const struct vigsp_rect *entries,
                                            uint32_t num_entries)
{
    struct vigs_server *server = user_data;
    struct vigs_surface *vigs_sfc;

    if (!server->initialized) {
        VIGS_LOG_ERROR("not initialized");
        return;
    }

    vigs_sfc = g_hash_table_lookup(server->surfaces, GUINT_TO_POINTER(sfc_id));

    if (!vigs_sfc) {
        VIGS_LOG_ERROR("surface %u not found", sfc_id);
        return;
    }

    vigs_sfc->draw_pixels(vigs_sfc,
                          server->vram_ptr + offset,
                          entries,
                          num_entries);

    vigs_sfc->is_dirty = true;
}

static void vigs_server_dispatch_copy(void *user_data,
                                      vigsp_surface_id src_id,
                                      vigsp_surface_id dst_id,
                                      const struct vigsp_copy *entries,
                                      uint32_t num_entries)
{
    struct vigs_server *server = user_data;
    struct vigs_surface *src;
    struct vigs_surface *dst;

    if (!server->initialized) {
        VIGS_LOG_ERROR("not initialized");
        return;
    }

    src = g_hash_table_lookup(server->surfaces, GUINT_TO_POINTER(src_id));

    if (!src) {
        VIGS_LOG_ERROR("src surface %u not found", src_id);
        return;
    }

    if (src_id == dst_id) {
        dst = src;
    } else {
        dst = g_hash_table_lookup(server->surfaces, GUINT_TO_POINTER(dst_id));

        if (!dst) {
            VIGS_LOG_ERROR("dst surface %u not found", dst_id);
            return;
        }
    }

    dst->copy(dst, src, entries, num_entries);

    dst->is_dirty = true;
}

static void vigs_server_dispatch_solid_fill(void *user_data,
                                            vigsp_surface_id sfc_id,
                                            vigsp_color color,
                                            const struct vigsp_rect *entries,
                                            uint32_t num_entries)
{
    struct vigs_server *server = user_data;
    struct vigs_surface *sfc;

    if (!server->initialized) {
        VIGS_LOG_ERROR("not initialized");
        return;
    }

    sfc = g_hash_table_lookup(server->surfaces, GUINT_TO_POINTER(sfc_id));

    if (!sfc) {
        VIGS_LOG_ERROR("surface %u not found", sfc_id);
        return;
    }

    sfc->solid_fill(sfc, color, entries, num_entries);

    sfc->is_dirty = true;
}

static void vigs_server_dispatch_set_plane(void *user_data,
                                           vigsp_u32 plane,
                                           vigsp_u32 width,
                                           vigsp_u32 height,
                                           vigsp_plane_format format,
                                           vigsp_surface_id surface_ids[4],
                                           const struct vigsp_rect *src_rect,
                                           int dst_x,
                                           int dst_y,
                                           const struct vigsp_size *dst_size,
                                           int z_pos,
                                           bool hflip,
                                           bool vflip,
                                           vigsp_rotation rotation)
{
    struct vigs_server *server = user_data;
    struct vigs_surface *surfaces[4] = { NULL, NULL, NULL, NULL };
    int i, num_buffers = vigs_format_num_buffers(format);

    if (!server->initialized) {
        VIGS_LOG_ERROR("not initialized");
        return;
    }

    if (plane >= VIGS_MAX_PLANES) {
        VIGS_LOG_ERROR("bad plane %u", plane);
        return;
    }

    for (i = 0; i < num_buffers; ++i) {
        if (surface_ids[i]) {
            surfaces[i] = g_hash_table_lookup(server->surfaces, GUINT_TO_POINTER(surface_ids[i]));

            if (!surfaces[i]) {
                VIGS_LOG_ERROR("surface %u not found", surface_ids[i]);
                return;
            }
        }
    }

    server->planes[plane].width = width;
    server->planes[plane].height = height;
    server->planes[plane].format = format;
    memcpy(server->planes[plane].surfaces, surfaces, sizeof(surfaces));
    server->planes[plane].src_rect = *src_rect;
    server->planes[plane].dst_x = dst_x;
    server->planes[plane].dst_y = dst_y;
    server->planes[plane].dst_size = *dst_size;
    server->planes[plane].z_pos = z_pos;
    server->planes[plane].hflip = hflip;
    server->planes[plane].vflip = vflip;
    server->planes[plane].rotation = rotation;
    server->planes[plane].is_dirty = true;
}

static void vigs_server_dispatch_ga_copy(void *user_data,
                                         vigsp_surface_id src_id,
                                         bool src_scanout,
                                         vigsp_offset src_offset,
                                         vigsp_u32 src_stride,
                                         vigsp_surface_id dst_id,
                                         vigsp_u32 dst_stride,
                                         const struct vigsp_copy *entry)
{
    struct vigs_server *server = user_data;
    struct vigs_surface *src;
    struct vigs_surface *dst;

    if (!server->initialized) {
        VIGS_LOG_ERROR("not initialized");
        return;
    }

    src = g_hash_table_lookup(server->surfaces, GUINT_TO_POINTER(src_id));

    if (!src) {
        VIGS_LOG_ERROR("src surface %u not found", src_id);
        return;
    }

    if (src_id == dst_id) {
        dst = src;
    } else {
        dst = g_hash_table_lookup(server->surfaces, GUINT_TO_POINTER(dst_id));

        if (!dst) {
            VIGS_LOG_ERROR("dst surface %u not found", dst_id);
            return;
        }
    }

    dst->ga_copy(dst, dst_stride,
                 src, (src_scanout ? (server->vram_ptr + src_offset) : NULL),
                 src_stride, entry);

    dst->is_dirty = true;
}

static void vigs_server_dispatch_convert(void *user_data,
                                         vigsp_surface_id src_id,
                                         vigsp_u32 src_format,
                                         vigsp_surface_id dst_id,
                                         vigsp_u32 dst_format,
                                         vigsp_bool y_invert)
{
    struct vigs_server *server = user_data;
    struct vigs_surface *src;
    struct vigs_surface *dst;

    if (!server->initialized) {
        VIGS_LOG_ERROR("not initialized");
        return;
    }

    src = g_hash_table_lookup(server->surfaces, GUINT_TO_POINTER(src_id));

    if (!src) {
        VIGS_LOG_ERROR("src surface %u not found", src_id);
        return;
    }

    if (src_id == dst_id) {
        dst = src;
    } else {
        dst = g_hash_table_lookup(server->surfaces, GUINT_TO_POINTER(dst_id));

        if (!dst) {
            VIGS_LOG_ERROR("dst surface %u not found", dst_id);
            return;
        }
    }


    dst->convert(dst, dst_format, src, src_format, y_invert);

    dst->is_dirty = true;
}

static void vigs_server_dispatch_batch_end(void *user_data,
                                           vigsp_fence_seq fence_seq)
{
    struct vigs_server *server = user_data;

    server->backend->batch_end(server->backend);

    if (fence_seq) {
        server->display_ops->fence_ack(server->display_user_data, fence_seq);
    }
}

static struct vigs_comm_batch_ops vigs_server_dispatch_batch_ops =
{
    .start = &vigs_server_dispatch_batch_start,
    .create_surface = &vigs_server_dispatch_create_surface,
    .destroy_surface = &vigs_server_dispatch_destroy_surface,
    .update_vram = &vigs_server_dispatch_update_vram,
    .update_gpu = &vigs_server_dispatch_update_gpu,
    .copy = &vigs_server_dispatch_copy,
    .solid_fill = &vigs_server_dispatch_solid_fill,
    .set_plane = &vigs_server_dispatch_set_plane,
    .ga_copy = &vigs_server_dispatch_ga_copy,
    .convert = &vigs_server_dispatch_convert,
    .end = &vigs_server_dispatch_batch_end
};

static void vigs_server_work(struct work_queue_item *wq_item)
{
    struct vigs_server_work_item *item = (struct vigs_server_work_item*)wq_item;

    vigs_comm_dispatch_batch(item->server->comm,
                             (uint8_t*)(item + 1),
                             &vigs_server_dispatch_batch_ops,
                             item->server);

    g_free(item);
}

static void vigs_server_capture_work(struct work_queue_item *wq_item)
{
    struct vigs_server_work_item *item = (struct vigs_server_work_item*)wq_item;
    struct vigs_server *server = item->server;
    struct vigs_surface *root_sfc = server->root_sfc;
    bool captured = false;
    void *pixels = NULL;

    if (!root_sfc) {
        VIGS_LOG_WARN("not ready to capture");
        server->capture_ops->process_captured(captured, pixels, 0, 0);
        return;
    }

    qemu_mutex_lock(&server->capture_mutex);

    pixels = vigs_server_get_capture_buffer(server, root_sfc);

    if (pixels) {
        captured = server->capture(server, root_sfc, pixels);
        composite_brightness_image_to_pixel(pixels,
                                            root_sfc->ws_sfc->width,
                                            root_sfc->ws_sfc->height);
    }

    server->capture_ops->process_captured(captured,
                                          pixels,
                                          root_sfc->ws_sfc->width,
                                          root_sfc->ws_sfc->height);

    qemu_mutex_unlock(&server->capture_mutex);

    g_free(item);
}

static void vigs_server_set_root_surface_work(struct work_queue_item *wq_item)
{
    struct vigs_server_set_root_surface_work_item *item =
        (struct vigs_server_set_root_surface_work_item*)wq_item;
    struct vigs_server *server = item->server;
    struct vigs_surface *sfc;

    if (!server->initialized) {
        VIGS_LOG_ERROR("not initialized");
        goto out;
    }

    if (item->id == 0) {
        if (server->root_sfc) {
            vigs_surface_set_scanout(server->root_sfc, NULL);
        }
        server->root_sfc = NULL;

        VIGS_LOG_TRACE("root surface reset");

        goto out;
    }

    sfc = g_hash_table_lookup(server->surfaces, GUINT_TO_POINTER(item->id));

    if (!sfc) {
        VIGS_LOG_ERROR("surface %u not found", item->id);
        goto out;
    }

    server->root_sfc = sfc;

    if (item->scanout) {
        vigs_surface_set_scanout(server->root_sfc,
                                 server->vram_ptr + item->offset);
    } else {
        vigs_surface_set_scanout(server->root_sfc, NULL);

        /*
         * We want to display it on next display update.
         */
        server->root_sfc->is_dirty = true;
    }

out:
    g_free(item);
}

static void vigs_server_update_display_work(struct work_queue_item *wq_item)
{
    struct vigs_server_work_item *item = (struct vigs_server_work_item*)wq_item;
    struct vigs_server *server = item->server;
    struct vigs_surface *root_sfc = server->root_sfc;
    bool planes_dirty = false;
    bool dirty = false;
    bool composited = false;
    int i, index;

    if (!root_sfc) {
        /*
         * If no root surface then this is a no-op.
         * TODO: Can planes be enabled without a root surface ?
         */
        goto out;
    }

    for (i = 0; i < VIGS_MAX_PLANES; ++i) {
        planes_dirty |= vigs_plane_dirty(&server->planes[i]);
    }

    if (root_sfc->ptr || root_sfc->is_dirty || planes_dirty) {
        /*
         * Composite root surface and planes.
         */
        composited = true;

        index = (&server->capture_buffers[0] == server->captured) ? 1 : 0;

        if ((server->capture_buffers[index].stride != root_sfc->stride) ||
            (server->capture_buffers[index].height != root_sfc->ws_sfc->height)) {
            g_free(server->capture_buffers[index].data);
            server->capture_buffers[index].data = g_malloc(root_sfc->stride * root_sfc->ws_sfc->height);
        }

        server->capture_buffers[index].width = root_sfc->ws_sfc->width;
        server->capture_buffers[index].height = root_sfc->ws_sfc->height;
        server->capture_buffers[index].stride = root_sfc->stride;
        server->capture_buffers[index].format = root_sfc->format;

        server->backend->batch_start(server->backend);
        dirty = server->backend->composite(root_sfc,
                                           &server->planes[0],
                                           planes_dirty,
                                           server->capture_buffers[index].data);
        server->backend->batch_end(server->backend);

        root_sfc->is_dirty = false;

        for (i = 0; i < VIGS_MAX_PLANES; ++i) {
            vigs_plane_reset_dirty(&server->planes[i]);
        }
    }

out:
    server->finish_update(server, composited, dirty);

    g_free(item);
}

static void vigs_server_dispatch_init(void *user_data)
{
    struct vigs_server *server = user_data;

    work_queue_wait(server->render_queue);

    if (server->initialized) {
        VIGS_LOG_ERROR("already initialized");
        return;
    }

    server->initialized = true;
}

static void vigs_server_dispatch_reset(void *user_data)
{
    struct vigs_server *server = user_data;
    GHashTableIter iter;
    gpointer key, value;

    if (server == NULL || server->initialized == false) {
        return;
    }

    work_queue_wait(server->render_queue);

    if (!server->initialized) {
        VIGS_LOG_ERROR("not initialized");
        return;
    }

    g_hash_table_iter_init(&iter, server->surfaces);
    while (g_hash_table_iter_next(&iter, &key, &value)) {
        struct vigs_surface *sfc = value;

        if (sfc != server->root_sfc) {
            vigs_server_unuse_surface(server, sfc);
            g_hash_table_iter_remove(&iter);
        }
    }
}

static void vigs_server_dispatch_exit(void *user_data)
{
    struct vigs_server *server = user_data;

    work_queue_wait(server->render_queue);

    if (!server->initialized) {
        VIGS_LOG_ERROR("not initialized");
        return;
    }

    vigs_server_reset(server);
}

static void vigs_server_dispatch_set_root_surface(void *user_data,
                                                  vigsp_surface_id id,
                                                  bool scanout,
                                                  vigsp_offset offset,
                                                  vigsp_fence_seq fence_seq)
{
    struct vigs_server *server = user_data;
    struct vigs_server_set_root_surface_work_item *item;
    uint32_t capture_fence_seq = 0;

    item = g_malloc(sizeof(*item));

    work_queue_item_init(&item->base, &vigs_server_set_root_surface_work);

    item->server = server;
    item->id = id;
    item->scanout = scanout;
    item->offset = offset;

    work_queue_add_item(server->render_queue, &item->base);

    qemu_mutex_lock(&server->capture_mutex);

    if (server->is_capturing) {
        capture_fence_seq = server->capture_fence_seq;
        server->capture_fence_seq = fence_seq;
    } else {
        capture_fence_seq = fence_seq;
    }

    qemu_mutex_unlock(&server->capture_mutex);

    if (capture_fence_seq) {
        server->display_ops->fence_ack(server->display_user_data,
                                       capture_fence_seq);
    }
}

static void vigs_server_dispatch_batch(void *user_data,
                                       const uint8_t *data,
                                       uint32_t size)
{
    struct vigs_server *server = user_data;
    struct vigs_server_work_item *item;

    item = g_malloc(sizeof(*item) + size);

    work_queue_item_init(&item->base, &vigs_server_work);

    item->server = server;
    memcpy((item + 1), data, size);

    work_queue_add_item(server->render_queue, &item->base);
}

static struct vigs_comm_ops vigs_server_dispatch_ops =
{
    .init = &vigs_server_dispatch_init,
    .reset = &vigs_server_dispatch_reset,
    .exit = &vigs_server_dispatch_exit,
    .set_root_surface = &vigs_server_dispatch_set_root_surface,
    .batch = &vigs_server_dispatch_batch
};

static void vigs_server_capture(void *data)
{
    struct vigs_server *server = (struct vigs_server*)data;
    struct vigs_server_work_item *item;

    item = g_malloc(sizeof(*item));

    work_queue_item_init(&item->base, &vigs_server_capture_work);

    item->server = server;

    work_queue_add_item(server->capture_queue, &item->base);
}

bool vigs_server_init(struct vigs_server *server,
                      uint8_t *vram_ptr,
                      uint8_t *ram_ptr,
                      struct vigs_display_ops *display_ops,
                      struct vigs_capture_ops *capture_ops,
                      void *display_user_data,
                      struct vigs_backend *backend,
                      struct work_queue *render_queue)
{
    server->wsi.ws_info = backend->ws_info;
    server->wsi.acquire_surface = &vigs_server_acquire_surface;
    server->wsi.fence_ack = &vigs_server_fence_ack;

    server->vram_ptr = vram_ptr;
    server->display_ops = display_ops;
    server->capture_ops = capture_ops;
    server->display_user_data = display_user_data;
    server->backend = backend;
    server->render_queue = render_queue;

    server->comm = vigs_comm_create(ram_ptr);

    if (!server->comm) {
        return false;
    }

    server->surfaces = g_hash_table_new_full(g_direct_hash,
                                             g_direct_equal,
                                             NULL,
                                             vigs_server_surface_destroy_func);

    qemu_mutex_init(&server->capture_mutex);

    server->captured = &server->capture_buffers[0];

    server->capture_queue = work_queue_create("capture_queue");
    server->capture_ops->register_listener(server,
                                           vigs_server_capture);

    return true;
}

void vigs_server_cleanup(struct vigs_server *server)
{
    vigs_server_reset(server);

    server->capture_ops->unregister_listener(server);

    g_hash_table_destroy(server->surfaces);
    vigs_comm_destroy(server->comm);
    server->backend->destroy(server->backend);
    qemu_mutex_destroy(&server->capture_mutex);
    g_free(server->capture_buffers[0].data);
    g_free(server->capture_buffers[1].data);
    g_free(server->capture_buffers[2].data);
}

void vigs_server_reset(struct vigs_server *server)
{
    GHashTableIter iter;
    gpointer key, value;

    if (server == NULL || server->initialized == false) {
        return;
    }

    work_queue_wait(server->render_queue);

    server->backend->batch_start(server->backend);

    g_hash_table_iter_init(&iter, server->surfaces);
    while (g_hash_table_iter_next(&iter, &key, &value)) {
        struct vigs_surface *sfc = value;

        vigs_server_unuse_surface(server, sfc);

        g_hash_table_iter_remove(&iter);
    }

    server->backend->batch_end(server->backend);

    server->initialized = false;
}

void vigs_server_dispatch(struct vigs_server *server,
                          uint32_t ram_offset)
{
    vigs_comm_dispatch(server->comm,
                       ram_offset,
                       &vigs_server_dispatch_ops,
                       server);
}

bool vigs_server_update_display(struct vigs_server *server, int invalidate_cnt)
{
    bool is_capturing = server->is_capturing;

    bool updated = server->begin_update(server, is_capturing, (invalidate_cnt > 0));

    if (!is_capturing) {
        struct vigs_server_work_item *item;

        item = g_malloc(sizeof(*item));

        work_queue_item_init(&item->base, &vigs_server_update_display_work);

        item->server = server;

        server->is_capturing = true;

        work_queue_add_item(server->render_queue, &item->base);
    }

    return updated;
}

bool vigs_server_display(struct vigs_server *server, bool *displayed)
{
    return server->display(server, displayed);
}

void *vigs_server_get_capture_buffer(struct vigs_server *server,
                                     struct vigs_surface *sfc)
{
    const int index = 2;

    if ((server->capture_buffers[index].stride != sfc->stride) ||
        (server->capture_buffers[index].height != sfc->ws_sfc->height)) {
        g_free(server->capture_buffers[index].data);
        server->capture_buffers[index].data = g_malloc(sfc->stride * sfc->ws_sfc->height);
    }

    server->capture_buffers[index].width = sfc->ws_sfc->width;
    server->capture_buffers[index].height = sfc->ws_sfc->height;
    server->capture_buffers[index].stride = sfc->stride;
    server->capture_buffers[index].format = sfc->format;

    return server->capture_buffers[index].data;
}

bool vigs_server_process_captured(struct vigs_server *server, bool force)
{
    bool updated = false;
    uint32_t display_stride, display_bpp;
    uint8_t *display_data;

    qemu_mutex_lock(&server->capture_mutex);

    if (!server->captured->data ||
        (!server->captured->dirty && !force)) {
        goto out;
    }

    server->captured->dirty = false;

    server->display_ops->resize(server->display_user_data,
                                server->captured->width,
                                server->captured->height);

    display_stride = server->display_ops->get_stride(server->display_user_data);
    display_bpp = server->display_ops->get_bpp(server->display_user_data);
    display_data = server->display_ops->get_data(server->display_user_data);

    if ((vigs_format_bpp(server->captured->format) != display_bpp) ||
        (server->captured->stride != display_stride)) {
        VIGS_LOG_CRITICAL("bpp/format mismatch");
        assert(false);
        goto out;
    }

    memcpy(display_data,
           server->captured->data,
           server->captured->stride * server->captured->height);

    updated = true;

out:
    qemu_mutex_unlock(&server->capture_mutex);

    return updated;
}

void vigs_server_finish_update_display(struct vigs_server *server, bool dirty)
{
    uint32_t capture_fence_seq = 0;

    qemu_mutex_lock(&server->capture_mutex);

    if (dirty) {
        int index = (&server->capture_buffers[0] == server->captured) ? 1 : 0;
        server->capture_buffers[index].dirty = true;
        server->captured = &server->capture_buffers[index];
    }

    server->is_capturing = false;
    capture_fence_seq = server->capture_fence_seq;
    server->capture_fence_seq = 0;

    qemu_mutex_unlock(&server->capture_mutex);

    if (capture_fence_seq) {
        server->display_ops->fence_ack(server->display_user_data,
                                       capture_fence_seq);
    }
}
