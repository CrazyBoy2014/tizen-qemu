/*
 * YaGL: Vulkan API
 *
 * Copyright (c) 2000 - 2017 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Vasily Ulyanov <v.ulyanov@samsung.com>
 * Vladislav Andresov <v.andresov@partner.samsung.com>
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

#include "yagl_host_vk_calls.h"
#include "yagl_vk_api.h"
#include "yagl_vk_driver.h"
#include "yagl_vk_api_ps.h"
#include "yagl_vk_api_ts.h"
#include "yagl_tls.h"
#include "yagl_log.h"
#include "yagl_process.h"
#include "yagl_thread.h"
#include "yagl_transport.h"

static YAGL_DEFINE_TLS(struct yagl_vk_api_ts *, vk_api_ts);

static void yagl_host_vk_dummy_func(struct yagl_transport *t)
{
    YAGL_LOG_FUNC_SET(yagl_host_vk_dummy_func);

    YAGL_LOG_DEBUG("Vulkan dummy call");
}

static yagl_api_func yagl_host_vk_get_func(struct yagl_api_ps *api_ps,
                                           uint32_t func_id)
{
    YAGL_LOG_FUNC_SET(yagl_host_vk_get_func);

    YAGL_LOG_DEBUG("func_id: %u", func_id);

    return yagl_host_vk_dummy_func;
}

static void yagl_host_vk_thread_init(struct yagl_api_ps *api_ps)
{
    struct yagl_vk_api_ps *vk_api_ps = (struct yagl_vk_api_ps *)api_ps;

    YAGL_LOG_FUNC_ENTER(yagl_host_vk_thread_init, NULL);

    vk_api_ts = g_malloc0(sizeof(*vk_api_ts));

    yagl_vk_api_ts_init(vk_api_ts, vk_api_ps->driver, vk_api_ps);

    cur_ts->vk_api_ts = vk_api_ts;

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_host_vk_batch_start(struct yagl_api_ps *api_ps)
{
    vk_api_ts = cur_ts->vk_api_ts;
}

static void yagl_host_vk_batch_end(struct yagl_api_ps *api_ps)
{
}

static void yagl_host_vk_thread_fini(struct yagl_api_ps *api_ps)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vk_thread_fini, NULL);

    vk_api_ts = cur_ts->vk_api_ts;

    yagl_vk_api_ts_cleanup(vk_api_ts);

    g_free(vk_api_ts);

    vk_api_ts = cur_ts->vk_api_ts = NULL;

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_host_vk_process_destroy(struct yagl_api_ps *api_ps)
{
    struct yagl_vk_api_ps *vk_api_ps = (struct yagl_vk_api_ps *)api_ps;

    YAGL_LOG_FUNC_ENTER(yagl_host_vk_process_destroy, NULL);

    yagl_vk_api_ps_cleanup(vk_api_ps);
    yagl_api_ps_cleanup(&vk_api_ps->base);

    g_free(vk_api_ps);

    YAGL_LOG_FUNC_EXIT(NULL);
}

struct yagl_api_ps *yagl_host_vk_process_init(struct yagl_api *api)
{
    struct yagl_vk_api *vk_api = (struct yagl_vk_api *)api;
    struct yagl_vk_api_ps *vk_api_ps;

    YAGL_LOG_FUNC_ENTER(yagl_host_vk_process_init, NULL);

    vk_api_ps = g_malloc0(sizeof(*vk_api_ps));

    yagl_api_ps_init(&vk_api_ps->base, api);

    vk_api_ps->base.thread_init = &yagl_host_vk_thread_init;
    vk_api_ps->base.batch_start = &yagl_host_vk_batch_start;
    vk_api_ps->base.get_func = &yagl_host_vk_get_func;
    vk_api_ps->base.batch_end = &yagl_host_vk_batch_end;
    vk_api_ps->base.thread_fini = &yagl_host_vk_thread_fini;
    vk_api_ps->base.destroy = &yagl_host_vk_process_destroy;

    yagl_vk_api_ps_init(vk_api_ps, vk_api->driver);

    YAGL_LOG_FUNC_EXIT(NULL);

    return &vk_api_ps->base;
}
