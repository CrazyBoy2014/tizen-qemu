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
#include "yagl_vk_calls.h"
#include "yagl_vk_api.h"
#include "yagl_vk_driver.h"
#include "yagl_vk_api_ps.h"
#include "yagl_vk_api_ts.h"
#include "yagl_vk_private.h"
#include "yagl_tls.h"
#include "yagl_log.h"
#include "yagl_process.h"
#include "yagl_thread.h"
#include "yagl_object_map.h"

static YAGL_DEFINE_TLS(struct yagl_vk_api_ts *, vk_api_ts);

/*
 * Vulkan objects.
 * @{
 */

struct yagl_vk_object
{
    struct yagl_object base;

    struct yagl_vk_driver *driver;

    yagl_vk_handle handle;

    VkDevice device;
};

static void yagl_vk_object_add(yagl_vk_object_name name,
                               yagl_vk_handle handle,
                               VkDevice device,
                               void (*destroy_func)(struct yagl_object */*obj*/))
{
    struct yagl_vk_object *obj;

    obj = g_malloc(sizeof(*obj));

    obj->base.global_name = 0; /* unused */
    obj->base.destroy = destroy_func;
    obj->driver = vk_api_ts->driver;
    obj->handle = handle;
    obj->device = device;

    yagl_object_map_add(cur_ts->ps->object_map,
                        (yagl_object_name)name,
                        &obj->base);
}

static __inline struct yagl_vk_object *yagl_vk_object_get(yagl_vk_object_name name)
{
    return (name > 0) ? (struct yagl_vk_object *)yagl_object_map_get_raw(cur_ts->ps->object_map, name) : NULL;
}

static __inline void yagl_vk_object_remove(yagl_vk_object_name name)
{
    yagl_object_map_remove(cur_ts->ps->object_map, name);
}

yagl_vk_handle yagl_vk_object_get_handle(yagl_vk_object_name name)
{
    struct yagl_vk_object *obj = yagl_vk_object_get(name);

    return obj ? obj->handle : (yagl_vk_handle)VK_NULL_HANDLE;
}

/*
 * TODO
 * 1. Define destructors for all object types.
 * 2. Remove yagl_host_tmp_vkCreateObject func.
 * {
 */
static void yagl_vk_object_destroy(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;

    YAGL_LOG_FUNC_ENTER(yagl_vk_object_destroy, "%llx", vk_obj->handle);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_tmp_vkCreateObject(yagl_vk_object_name name);
void yagl_host_tmp_vkCreateObject(yagl_vk_object_name name)
{
    yagl_vk_object_add(name,
                       VK_NULL_HANDLE,
                       VK_NULL_HANDLE,
                       yagl_vk_object_destroy);
    yagl_vk_object_remove(name);
}

/*
 * @}
 */

/*
 * @}
 */

static yagl_api_func yagl_host_vk_get_func(struct yagl_api_ps *api_ps,
                                           uint32_t func_id)
{
    if (func_id >= yagl_vk_api_num_funcs) {
        return NULL;
    } else {
        return yagl_vk_api_funcs[func_id];
    }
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

/*
 * yagl_host_* calls implementation.
 * @{
 */

void yagl_host_vkGetPhysicalDeviceProperties(VkPhysicalDeviceProperties *pProperties)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkGetPhysicalDeviceProperties, NULL);

    *pProperties = vk_api_ts->driver->pdev_props;

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkGetPhysicalDeviceFeatures(VkPhysicalDeviceFeatures *pFeatures)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkGetPhysicalDeviceFeatures, NULL);

    *pFeatures = vk_api_ts->driver->pdev_features;

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkGetPhysicalDeviceFormatProperties(VkFormat format, VkFormatProperties *pFormatProperties)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkGetPhysicalDeviceFormatProperties, NULL);

    vk_api_ts->driver->GetPhysicalDeviceFormatProperties(vk_api_ts->driver->pdev,
                                                         format,
                                                         pFormatProperties);

    YAGL_LOG_FUNC_EXIT(NULL);
}

VkResult yagl_host_vkGetPhysicalDeviceImageFormatProperties(VkFormat format, VkImageType type, VkImageTiling tiling, VkImageUsageFlags usage, VkImageCreateFlags flags, VkImageFormatProperties *pImageFormatProperties)
{
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkGetPhysicalDeviceImageFormatProperties, NULL);

    result = vk_api_ts->driver->GetPhysicalDeviceImageFormatProperties(vk_api_ts->driver->pdev,
                                                                       format,
                                                                       type,
                                                                       tiling,
                                                                       usage,
                                                                       flags,
                                                                       pImageFormatProperties);

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

/*
 * @}
 */
