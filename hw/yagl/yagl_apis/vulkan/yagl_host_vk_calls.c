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
#include "hw/vigs/winsys.h"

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

struct yagl_vk_descriptor_set
{
    struct yagl_vk_object base;

    VkDescriptorPool pool;
};

struct yagl_vk_command_buffer
{
    struct yagl_vk_object base;

    VkCommandPool pool;
};

struct yagl_vk_presentable_image
{
    struct yagl_vk_object base;

    VkDeviceMemory memory;

    struct winsys_surface *sfc;
};

static void yagl_vk_object_init(struct yagl_vk_object *obj,
                                yagl_vk_object_name name,
                                yagl_vk_handle handle,
                                VkDevice device,
                                void (*destroy_func)(struct yagl_object */*obj*/))
{
    obj->base.global_name = 0; /* unused */
    obj->base.destroy = destroy_func;
    obj->driver = vk_api_ts->driver;
    obj->handle = handle;
    obj->device = device;
}

static void yagl_vk_object_add(yagl_vk_object_name name,
                               yagl_vk_handle handle,
                               VkDevice device,
                               void (*destroy_func)(struct yagl_object */*obj*/))
{
    struct yagl_vk_object *obj;

    obj = g_malloc(sizeof(*obj));

    yagl_vk_object_init(obj, name, handle, device, destroy_func);

    yagl_object_map_add(vk_api_ts->ps->object_map,
                        (yagl_object_name)name,
                        &obj->base);
}

static void yagl_vk_pool_add(yagl_vk_object_name name,
                             yagl_vk_handle handle,
                             VkDevice device,
                             void (*destroy_func)(struct yagl_object */*obj*/))
{
    struct yagl_vk_object *obj;

    obj = g_malloc(sizeof(*obj));

    yagl_vk_object_init(obj, name, handle, device, destroy_func);

    yagl_object_map_add(vk_api_ts->ps->pool_map,
                        (yagl_object_name)name,
                        &obj->base);
}

static void yagl_vk_descriptor_set_add(yagl_vk_object_name name,
                                       yagl_vk_handle handle,
                                       VkDevice device,
                                       VkDescriptorPool pool,
                                       void (*destroy_func)(struct yagl_object */*obj*/))
{
    struct yagl_vk_descriptor_set *set;

    set = g_malloc(sizeof(*set));

    yagl_vk_object_init(&set->base, name, handle, device, destroy_func);
    set->pool = pool;

    yagl_object_map_add(vk_api_ts->ps->object_map,
                        (yagl_object_name)name,
                        &set->base.base);
}

static void yagl_vk_command_buffer_add(yagl_vk_object_name name,
                                       yagl_vk_handle handle,
                                       VkDevice device,
                                       VkCommandPool pool,
                                       void (*destroy_func)(struct yagl_object */*obj*/))
{
    struct yagl_vk_command_buffer *cmd;

    cmd = g_malloc(sizeof(*cmd));

    yagl_vk_object_init(&cmd->base, name, handle, device, destroy_func);
    cmd->pool = pool;

    yagl_object_map_add(vk_api_ts->ps->object_map,
                        (yagl_object_name)name,
                        &cmd->base.base);
}

static void yagl_vk_presentable_image_add(yagl_vk_object_name name,
                                          yagl_vk_handle handle,
                                          VkDevice device,
                                          VkDeviceMemory memory,
                                          struct winsys_surface *sfc,
                                          void (*destroy_func)(struct yagl_object */*obj*/))
{
    struct yagl_vk_presentable_image *image;

    image = g_malloc(sizeof(*image));

    yagl_vk_object_init(&image->base, name, handle, device, destroy_func);

    sfc->acquire(sfc);

    image->memory = memory;
    image->sfc = sfc;

    yagl_object_map_add(vk_api_ts->ps->object_map,
                        (yagl_object_name)name,
                        &image->base.base);
}

static __inline struct yagl_vk_object *yagl_vk_object_get(yagl_vk_object_name name)
{
    struct yagl_vk_object *obj = NULL;

    if (name > 0) {
        obj = (struct yagl_vk_object *)
            yagl_object_map_get_raw(vk_api_ts->ps->object_map, name);

        if (obj == NULL) {
            obj = (struct yagl_vk_object *)
                yagl_object_map_get_raw(vk_api_ts->ps->pool_map, name);
        }

        assert(obj);
    }

    return obj;
}

static __inline void yagl_vk_object_remove(yagl_vk_object_name name)
{
    int deleted = yagl_object_map_remove_raw(vk_api_ts->ps->object_map, name);

    if (!deleted) {
        deleted = yagl_object_map_remove_raw(vk_api_ts->ps->pool_map, name);
    }

    assert(deleted);
}

yagl_vk_handle yagl_vk_object_get_handle(yagl_vk_object_name name)
{
    struct yagl_vk_object *obj = yagl_vk_object_get(name);

    return obj ? obj->handle : (yagl_vk_handle)VK_NULL_HANDLE;
}


/*
 * @}
 */

/*
 * Vulkan object destructors.
 * @{
 */

static void yagl_vk_memory_free(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;
    struct yagl_vk_driver *driver = vk_obj->driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_buffer_destroy, "%llx", vk_obj->handle);

    driver->FreeMemory(vk_obj->device,
                       YAGL_TO_VK_HANDLE_NODISP(VkDeviceMemory, vk_obj->handle),
                       NULL);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_fence_destroy(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;
    struct yagl_vk_driver *driver = vk_obj->driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_fence_destroy, "%llx", vk_obj->handle);

    driver->DestroyFence(vk_obj->device,
                         YAGL_TO_VK_HANDLE_NODISP(VkFence, vk_obj->handle),
                         NULL);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_semaphore_destroy(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;
    struct yagl_vk_driver *driver = vk_obj->driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_semaphore_destroy, "%llx", vk_obj->handle);

    driver->DestroySemaphore(vk_obj->device,
                             YAGL_TO_VK_HANDLE_NODISP(VkSemaphore,
                                                      vk_obj->handle),
                             NULL);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_event_destroy(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;
    struct yagl_vk_driver *driver = vk_obj->driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_event_destroy, "%llx", vk_obj->handle);

    driver->DestroyEvent(vk_obj->device,
                         YAGL_TO_VK_HANDLE_NODISP(VkEvent, vk_obj->handle),
                         NULL);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_query_pool_destroy(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;
    struct yagl_vk_driver *driver = vk_obj->driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_query_pool_destroy, "%llx", vk_obj->handle);

    driver->DestroyQueryPool(vk_obj->device,
                             YAGL_TO_VK_HANDLE_NODISP(VkQueryPool,
                                                      vk_obj->handle),
                             NULL);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_buffer_destroy(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;
    struct yagl_vk_driver *driver = vk_obj->driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_buffer_destroy, "%llx", vk_obj->handle);

    driver->DestroyBuffer(vk_obj->device,
                          YAGL_TO_VK_HANDLE_NODISP(VkBuffer, vk_obj->handle),
                          NULL);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_buffer_view_destroy(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;
    struct yagl_vk_driver *driver = vk_obj->driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_buffer_view_destroy, "%llx", vk_obj->handle);

    driver->DestroyBufferView(vk_obj->device,
                              YAGL_TO_VK_HANDLE_NODISP(VkBufferView,
                                                       vk_obj->handle),
                              NULL);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_image_destroy(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;
    struct yagl_vk_driver *driver = vk_obj->driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_image_destroy, "%llx", vk_obj->handle);

    driver->DestroyImage(vk_obj->device,
                         YAGL_TO_VK_HANDLE_NODISP(VkImage, vk_obj->handle),
                         NULL);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_image_view_destroy(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;
    struct yagl_vk_driver *driver = vk_obj->driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_image_view_destroy, "%llx", vk_obj->handle);

    driver->DestroyImageView(vk_obj->device,
                             YAGL_TO_VK_HANDLE_NODISP(VkImageView,
                                                      vk_obj->handle),
                             NULL);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_shader_module_destroy(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;
    struct yagl_vk_driver *driver = vk_obj->driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_shader_module_destroy, "%llx", vk_obj->handle);

    driver->DestroyShaderModule(vk_obj->device,
                                YAGL_TO_VK_HANDLE_NODISP(VkShaderModule,
                                                         vk_obj->handle),
                                NULL);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_pipeline_cache_destroy(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;
    struct yagl_vk_driver *driver = vk_obj->driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_pipeline_cache_destroy, "%llx", vk_obj->handle);

    driver->DestroyPipelineCache(vk_obj->device,
                                 YAGL_TO_VK_HANDLE_NODISP(VkPipelineCache,
                                                          vk_obj->handle),
                                 NULL);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_pipeline_destroy(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;
    struct yagl_vk_driver *driver = vk_obj->driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_pipeline_destroy, "%llx", vk_obj->handle);

    driver->DestroyPipeline(vk_obj->device,
                            YAGL_TO_VK_HANDLE_NODISP(VkPipeline,
                                                     vk_obj->handle),
                            NULL);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_pipeline_layout_destroy(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;
    struct yagl_vk_driver *driver = vk_obj->driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_pipeline_layout_destroy, "%llx", vk_obj->handle);

    driver->DestroyPipelineLayout(vk_obj->device,
                                  YAGL_TO_VK_HANDLE_NODISP(VkPipelineLayout,
                                                           vk_obj->handle),
                                  NULL);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_sampler_destroy(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;
    struct yagl_vk_driver *driver = vk_obj->driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_sampler_destroy, "%llx", vk_obj->handle);

    driver->DestroySampler(vk_obj->device,
                           YAGL_TO_VK_HANDLE_NODISP(VkSampler, vk_obj->handle),
                           NULL);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_descriptor_set_layout_destroy(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;
    struct yagl_vk_driver *driver = vk_obj->driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_descriptor_set_layout_destroy, "%llx", vk_obj->handle);

    driver->DestroyDescriptorSetLayout(vk_obj->device,
                                       YAGL_TO_VK_HANDLE_NODISP(VkDescriptorSetLayout,
                                                                vk_obj->handle),
                                       NULL);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_descriptor_pool_destroy(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;
    struct yagl_vk_driver *driver = vk_obj->driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_descriptor_pool_destroy, "%llx", vk_obj->handle);

    driver->DestroyDescriptorPool(vk_obj->device,
                                  YAGL_TO_VK_HANDLE_NODISP(VkDescriptorPool,
                                                           vk_obj->handle),
                                  NULL);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_descriptor_set_free(struct yagl_object *obj)
{
    struct yagl_vk_descriptor_set *set = (struct yagl_vk_descriptor_set *)obj;
    struct yagl_vk_driver *driver = set->base.driver;
    VkDescriptorSet vk_set = YAGL_TO_VK_HANDLE_NODISP(VkDescriptorSet,
                                                      set->base.handle);

    YAGL_LOG_FUNC_ENTER(yagl_vk_descriptor_set_free, "%llx", set->base.handle);

    driver->FreeDescriptorSets(set->base.device, set->pool, 1, &vk_set);

    g_free(set);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_framebuffer_destroy(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;
    struct yagl_vk_driver *driver = vk_obj->driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_framebuffer_destroy, "%llx", vk_obj->handle);

    driver->DestroyFramebuffer(vk_obj->device,
                               YAGL_TO_VK_HANDLE_NODISP(VkFramebuffer,
                                                        vk_obj->handle),
                               NULL);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_render_pass_destroy(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;
    struct yagl_vk_driver *driver = vk_obj->driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_render_pass_destroy, "%llx", vk_obj->handle);

    driver->DestroyRenderPass(vk_obj->device,
                              YAGL_TO_VK_HANDLE_NODISP(VkRenderPass,
                                                       vk_obj->handle),
                              NULL);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_command_pool_destroy(struct yagl_object *obj)
{
    struct yagl_vk_object *vk_obj = (struct yagl_vk_object *)obj;
    struct yagl_vk_driver *driver = vk_obj->driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_command_pool_destroy, "%llx", vk_obj->handle);

    driver->DestroyCommandPool(vk_obj->device,
                               YAGL_TO_VK_HANDLE_NODISP(VkCommandPool,
                                                        vk_obj->handle),
                               NULL);

    g_free(vk_obj);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_command_buffer_free(struct yagl_object *obj)
{
    struct yagl_vk_command_buffer *cmd = (struct yagl_vk_command_buffer *)obj;
    struct yagl_vk_driver *driver = cmd->base.driver;
    VkCommandBuffer vk_cmd = YAGL_TO_VK_HANDLE(VkCommandBuffer,
                                               cmd->base.handle);

    YAGL_LOG_FUNC_ENTER(yagl_vk_command_buffer_free, "%llx", cmd->base.handle);

    driver->FreeCommandBuffers(cmd->base.device, cmd->pool, 1, &vk_cmd);

    g_free(cmd);

    YAGL_LOG_FUNC_EXIT(NULL);
}

static void yagl_vk_presentable_image_destroy(struct yagl_object *obj)
{
    struct yagl_vk_presentable_image *image =
        (struct yagl_vk_presentable_image *)obj;
    struct yagl_vk_driver *driver = image->base.driver;

    YAGL_LOG_FUNC_ENTER(yagl_vk_presentable_image_destroy,
                        "%llx", image->base.handle);

    driver->DestroyImage(image->base.device,
                         YAGL_TO_VK_HANDLE_NODISP(VkImage, image->base.handle),
                         NULL);

    driver->FreeMemory(image->base.device, image->memory, NULL);

    image->sfc->release(image->sfc);

    g_free(image);

    YAGL_LOG_FUNC_EXIT(NULL);
}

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

    /*
     * Ensure the device has finished with our objects.
     */
    vk_api_ps->driver->DeviceWaitIdle(vk_api_ps->driver->device);

    yagl_object_map_remove_all(vk_api_ps->object_map);
    yagl_object_map_destroy(vk_api_ps->object_map);

    /*
     * Note: pool_map shall be cleaned-up only after all items in object_map are
     * destroyed.
     */
    yagl_object_map_remove_all(vk_api_ps->pool_map);
    yagl_object_map_destroy(vk_api_ps->pool_map);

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
    vk_api_ps->object_map = yagl_object_map_create();
    vk_api_ps->pool_map = yagl_object_map_create();

    YAGL_LOG_FUNC_EXIT(NULL);

    return &vk_api_ps->base;
}

/*
 * yagl_host_* calls implementation.
 * @{
 */

void yagl_host_vkDeleteObjects(uint32_t objectCount, const yagl_vk_object_name *objects)
{
    uint32_t i;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkDeleteObjects, NULL);

    for (i = 0; i < objectCount; i++) {
        yagl_vk_object_remove(objects[i]);
    }

    YAGL_LOG_FUNC_EXIT(NULL);
}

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

void yagl_host_vkGetPhysicalDeviceMemoryProperties(VkPhysicalDeviceMemoryProperties *pMemoryProperties)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkGetPhysicalDeviceMemoryProperties, NULL);

    *pMemoryProperties = vk_api_ts->driver->pdev_mem_props;

    YAGL_LOG_FUNC_EXIT(NULL);
}

VkResult yagl_host_vkQueueSubmit(uint32_t submitCount, const VkSubmitInfo *pSubmits, VkFence fence)
{
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkQueueSubmit, NULL);

    result = vk_api_ts->driver->QueueSubmit(vk_api_ts->driver->queue,
                                            submitCount,
                                            pSubmits,
                                            fence);

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkQueueWaitIdle(void)
{
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkQueueWaitIdle, NULL);

    result = vk_api_ts->driver->QueueWaitIdle(vk_api_ts->driver->queue);

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

void yagl_host_vkGetImageSparseMemoryRequirements(VkImage image,
                                                  uint32_t *pSparseMemoryRequirementCount,
                                                  VkSparseImageMemoryRequirements *pSparseMemoryRequirements)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkGetImageSparseMemoryRequirements, NULL);

    vk_api_ts->driver->GetImageSparseMemoryRequirements(vk_api_ts->driver->device,
                                                        image,
                                                        pSparseMemoryRequirementCount,
                                                        pSparseMemoryRequirements);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkGetPhysicalDeviceSparseImageFormatProperties(VkPhysicalDevice physicalDevice,
                                                              VkFormat format,
                                                              VkImageType type,
                                                              VkSampleCountFlagBits samples,
                                                              VkImageUsageFlags usage,
                                                              VkImageTiling tiling,
                                                              uint32_t *pPropertyCount,
                                                              VkSparseImageFormatProperties *pProperties)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkGetPhysicalDeviceSparseImageFormatProperties, NULL);

    vk_api_ts->driver->GetPhysicalDeviceSparseImageFormatProperties(physicalDevice,
                                                                    format,
                                                                    type,
                                                                    samples,
                                                                    usage,
                                                                    tiling,
                                                                    pPropertyCount,
                                                                    pProperties);

    YAGL_LOG_FUNC_EXIT(NULL);
}

VkResult yagl_host_vkQueueBindSparse(uint32_t bindInfoCount,
                                     const VkBindSparseInfo *pBindInfo,
                                     VkFence fence)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkQueueBindSparse, NULL);
    VkResult result;

    result = vk_api_ts->driver->QueueBindSparse(vk_api_ts->driver->queue,
                                                bindInfoCount,
                                                pBindInfo,
                                                fence);

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkCreateFence(yagl_vk_object_name fence_name, const VkFenceCreateInfo *pCreateInfo)
{
    VkFence fence;
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreateFence, NULL);

    result = vk_api_ts->driver->CreateFence(vk_api_ts->driver->device,
                                            pCreateInfo,
                                            NULL,
                                            &fence);

    if (result == VK_SUCCESS) {
        yagl_vk_object_add(fence_name,
                           VK_TO_YAGL_HANDLE_NODISP(fence),
                           vk_api_ts->driver->device,
                           yagl_vk_fence_destroy);
    }

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkResetFences(uint32_t fenceCount, const VkFence *pFences)
{
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkResetFences, NULL);

    result = vk_api_ts->driver->ResetFences(vk_api_ts->driver->device,
                                            fenceCount,
                                            pFences);

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkWaitForFences(uint32_t fenceCount, const VkFence *pFences, VkBool32 waitAll, uint64_t timeout)
{
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkWaitForFences, NULL);

    result = vk_api_ts->driver->WaitForFences(vk_api_ts->driver->device,
                                              fenceCount,
                                              pFences,
                                              waitAll,
                                              timeout);

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkAllocateMemory(yagl_vk_object_name name, const VkMemoryAllocateInfo *pAllocateInfo)
{
    VkDeviceMemory memory;
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkAllocateMemory, NULL);

    result = vk_api_ts->driver->AllocateMemory(vk_api_ts->driver->device,
                                               pAllocateInfo,
                                               NULL,
                                               &memory);

    if (result == VK_SUCCESS) {
        yagl_vk_object_add(name,
                           VK_TO_YAGL_HANDLE_NODISP(memory),
                           vk_api_ts->driver->device,
                           yagl_vk_memory_free);
    }

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkFlushMappedMemoryRanges(VkDeviceMemory memory, uint32_t memoryRangeCount, const VkDeviceSize *pMemoryRanges, VkDeviceSize memorySize, const void *pMemory)
{
    const void *data_ptr = pMemory;
    void *map_ptr;
    int i;
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkFlushMappedMemoryRanges, NULL);

    result = vk_api_ts->driver->MapMemory(vk_api_ts->driver->device,
                                          memory,
                                          0,
                                          VK_WHOLE_SIZE,
                                          0,
                                          &map_ptr);

    if (result != VK_SUCCESS) {
        YAGL_LOG_ERROR("vkMapMemory failed");
        goto out;
    }

    for (i = 0; i < (memoryRangeCount / 2); i++) {
        VkDeviceSize offset = pMemoryRanges[(i * 2) + 0];
        VkDeviceSize size = pMemoryRanges[(i * 2) + 1];

        map_ptr += offset;

        if (i > 0) {
            data_ptr += offset;
        }

        if ((data_ptr + size) > (pMemory + memorySize)) {
            YAGL_LOG_ERROR("out of range");
            result = VK_ERROR_OUT_OF_DEVICE_MEMORY;
            goto out_unmap;
        }

        memcpy(map_ptr, data_ptr, size);

        data_ptr += size;
    }

out_unmap:
    vk_api_ts->driver->UnmapMemory(vk_api_ts->driver->device, memory);

out:
    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkInvalidateMappedMemoryRanges(VkDeviceMemory memory, uint32_t memoryRangeCount, const VkDeviceSize *pMemoryRanges, VkDeviceSize memorySize, void *pMemory)
{
    void *map_ptr, *data_ptr = pMemory;
    int i;
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkInvalidateMappedMemoryRanges, NULL);

    result = vk_api_ts->driver->MapMemory(vk_api_ts->driver->device,
                                          memory,
                                          0,
                                          VK_WHOLE_SIZE,
                                          0,
                                          &map_ptr);

    if (result != VK_SUCCESS) {
        YAGL_LOG_ERROR("vkMapMemory failed");
        goto out;
    }

    for (i = 0; i < (memoryRangeCount / 2); i++) {
        VkDeviceSize offset = pMemoryRanges[(i * 2) + 0];
        VkDeviceSize size = pMemoryRanges[(i * 2) + 1];

        map_ptr += offset;

        if (i > 0) {
            data_ptr += offset;
        }

        if ((data_ptr + size) > (pMemory + memorySize)) {
            YAGL_LOG_ERROR("out of range");
            result = VK_ERROR_OUT_OF_DEVICE_MEMORY;
            goto out_unmap;
        }

        memcpy(data_ptr, map_ptr, size);

        data_ptr += size;
    }

out_unmap:
    vk_api_ts->driver->UnmapMemory(vk_api_ts->driver->device, memory);

out:
    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

void yagl_host_vkGetImageMemoryRequirements(VkImage image, VkMemoryRequirements *pMemoryRequirements)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkGetImageMemoryRequirements, NULL);

    vk_api_ts->driver->GetImageMemoryRequirements(vk_api_ts->driver->device,
                                                  image,
                                                  pMemoryRequirements);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkGetBufferMemoryRequirements(VkBuffer buffer, VkMemoryRequirements *pMemoryRequirements)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkGetBufferMemoryRequirements, NULL);

    vk_api_ts->driver->GetBufferMemoryRequirements(vk_api_ts->driver->device,
                                                   buffer,
                                                   pMemoryRequirements);

    YAGL_LOG_FUNC_EXIT(NULL);
}

VkResult yagl_host_vkCreateSemaphore(yagl_vk_object_name semaphore_name,
                                     const VkSemaphoreCreateInfo *pCreateInfo)
{
    VkSemaphore semaphore;
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreateSemaphore, NULL);

    result = vk_api_ts->driver->CreateSemaphore(vk_api_ts->driver->device,
                                                pCreateInfo,
                                                NULL,
                                                &semaphore);

    if (result == VK_SUCCESS) {
        yagl_vk_object_add(semaphore_name,
                           VK_TO_YAGL_HANDLE_NODISP(semaphore),
                           vk_api_ts->driver->device,
                           yagl_vk_semaphore_destroy);
    }

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkCreateEvent(yagl_vk_object_name event_name,
                                 const VkEventCreateInfo *pCreateInfo)
{
    VkEvent event;
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreateEvent, NULL);

    result = vk_api_ts->driver->CreateEvent(vk_api_ts->driver->device,
                                            pCreateInfo,
                                            NULL,
                                            &event);

    if (result == VK_SUCCESS) {
        yagl_vk_object_add(event_name,
                           VK_TO_YAGL_HANDLE_NODISP(event),
                           vk_api_ts->driver->device,
                           yagl_vk_event_destroy);
    }

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkGetEventStatus(VkEvent event)
{
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkGetEventStatus, NULL);

    result = vk_api_ts->driver->GetEventStatus(vk_api_ts->driver->device,
                                               event);

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkSetEvent(VkEvent event)
{
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkSetEvent, NULL);

    result = vk_api_ts->driver->SetEvent(vk_api_ts->driver->device,
                                         event);

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkResetEvent(VkEvent event)
{
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkResetEvent, NULL);

    result = vk_api_ts->driver->ResetEvent(vk_api_ts->driver->device,
                                           event);

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkCreateQueryPool(yagl_vk_object_name query_pool_name,
                                     const VkQueryPoolCreateInfo *pCreateInfo)
{
    VkQueryPool query_pool;
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreateQueryPool, NULL);

    result = vk_api_ts->driver->CreateQueryPool(vk_api_ts->driver->device,
                                                pCreateInfo,
                                                NULL,
                                                &query_pool);

    if (result == VK_SUCCESS) {
        yagl_vk_object_add(query_pool_name,
                           VK_TO_YAGL_HANDLE_NODISP(query_pool),
                           vk_api_ts->driver->device,
                           yagl_vk_query_pool_destroy);
    }

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkGetQueryPoolResults(VkQueryPool queryPool,
                                         uint32_t firstQuery,
                                         uint32_t queryCount,
                                         size_t dataSize,
                                         void *pData,
                                         VkDeviceSize stride,
                                         VkQueryResultFlags flags)
{
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkGetQueryPoolResults, NULL);

    result = vk_api_ts->driver->GetQueryPoolResults(vk_api_ts->driver->device,
                                                    queryPool,
                                                    firstQuery,
                                                    queryCount,
                                                    dataSize,
                                                    pData,
                                                    stride,
                                                    flags);

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkCreateBuffer(yagl_vk_object_name buffer_name,
                                  const VkBufferCreateInfo *pCreateInfo)
{
    VkBuffer buffer;
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreateBuffer, NULL);

    result = vk_api_ts->driver->CreateBuffer(vk_api_ts->driver->device,
                                             pCreateInfo,
                                             NULL,
                                             &buffer);

    if (result == VK_SUCCESS) {
        yagl_vk_object_add(buffer_name,
                           VK_TO_YAGL_HANDLE_NODISP(buffer),
                           vk_api_ts->driver->device,
                           yagl_vk_buffer_destroy);
    }

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkBindBufferMemory(VkBuffer buffer,
                                      VkDeviceMemory memory,
                                      VkDeviceSize memoryOffset)
{
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkBindBufferMemory, NULL);

    result = vk_api_ts->driver->BindBufferMemory(vk_api_ts->driver->device,
                                                 buffer,
                                                 memory,
                                                 memoryOffset);

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkCreateBufferView(yagl_vk_object_name buffer_view_name,
                                      const VkBufferViewCreateInfo *pCreateInfo)
{
    VkBufferView buffer_view;
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreateBufferView, NULL);

    result = vk_api_ts->driver->CreateBufferView(vk_api_ts->driver->device,
                                                 pCreateInfo,
                                                 NULL,
                                                 &buffer_view);

    if (result == VK_SUCCESS) {
        yagl_vk_object_add(buffer_view_name,
                           VK_TO_YAGL_HANDLE_NODISP(buffer_view),
                           vk_api_ts->driver->device,
                           yagl_vk_buffer_view_destroy);
    }

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkCreateImage(yagl_vk_object_name image_name,
                                 const VkImageCreateInfo *pCreateInfo)
{
    VkImage image;
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreateImage, NULL);

    result = vk_api_ts->driver->CreateImage(vk_api_ts->driver->device,
                                            pCreateInfo,
                                            NULL,
                                            &image);

    if (result == VK_SUCCESS) {
        yagl_vk_object_add(image_name,
                           VK_TO_YAGL_HANDLE_NODISP(image),
                           vk_api_ts->driver->device,
                           yagl_vk_image_destroy);
    }

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkBindImageMemory(VkImage image,
                                     VkDeviceMemory memory,
                                     VkDeviceSize memoryOffset)
{
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkBindImageMemory, NULL);

    result = vk_api_ts->driver->BindImageMemory(vk_api_ts->driver->device,
                                                image,
                                                memory,
                                                memoryOffset);

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

void yagl_host_vkGetImageSubresourceLayout(VkImage image,
                                           const VkImageSubresource *pSubresource,
                                           VkSubresourceLayout *pLayout)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkGetImageSubresourceLayout, NULL);

    vk_api_ts->driver->GetImageSubresourceLayout(vk_api_ts->driver->device,
                                                 image,
                                                 pSubresource,
                                                 pLayout);

    YAGL_LOG_FUNC_EXIT(NULL);
}

VkResult yagl_host_vkCreateImageView(yagl_vk_object_name image_view_name,
                                     const VkImageViewCreateInfo *pCreateInfo)
{
    VkResult result;
    VkImageView image_view;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreateImageView, NULL);

    result = vk_api_ts->driver->CreateImageView(vk_api_ts->driver->device,
                                                pCreateInfo,
                                                NULL,
                                                &image_view);

    if (result == VK_SUCCESS) {
        yagl_vk_object_add(image_view_name,
                           VK_TO_YAGL_HANDLE_NODISP(image_view),
                           vk_api_ts->driver->device,
                           yagl_vk_image_view_destroy);
    }

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkCreateShaderModule(yagl_vk_object_name shader_name,
                                        const VkShaderModuleCreateInfo *pCreateInfo)
{
    VkResult result;
    VkShaderModule shader_module;
    VkShaderModuleCreateInfo fixed_info = *pCreateInfo;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreateShaderModule, NULL);

    /*
     * FIXME Since pCode is handled as an array of uint32_t elements, we have to
     * fixup codeSize before putting the struct into the transport. Here we need
     * to restore the proper value before passing it to Vulkan.
     *
     * This is a workaround. Check also comments in platform yagl package.
     */
    fixed_info.codeSize *= sizeof(*(pCreateInfo->pCode));

    result = vk_api_ts->driver->CreateShaderModule(vk_api_ts->driver->device,
                                                   &fixed_info,
                                                   NULL,
                                                   &shader_module);

    if (result == VK_SUCCESS) {
        yagl_vk_object_add(shader_name,
                           VK_TO_YAGL_HANDLE_NODISP(shader_module),
                           vk_api_ts->driver->device,
                           yagl_vk_shader_module_destroy);
    }

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkCreatePipelineCache(yagl_vk_object_name pipeline_cache_name,
                                         const VkPipelineCacheCreateInfo *pCreateInfo)
{
    VkResult result;
    VkPipelineCache pipeline_cache;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreatePipelineCache, NULL);

    result = vk_api_ts->driver->CreatePipelineCache(vk_api_ts->driver->device,
                                                    pCreateInfo,
                                                    NULL,
                                                    &pipeline_cache);

    if (result == VK_SUCCESS) {
        yagl_vk_object_add(pipeline_cache_name,
                           VK_TO_YAGL_HANDLE_NODISP(pipeline_cache),
                           vk_api_ts->driver->device,
                           yagl_vk_pipeline_cache_destroy);
    }

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkGetPipelineCacheData(VkPipelineCache pipelineCache,
                                          size_t *pDataSize,
                                          void *pData)
{
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkGetPipelineCacheData, NULL);

    result = vk_api_ts->driver->GetPipelineCacheData(vk_api_ts->driver->device,
                                                     pipelineCache,
                                                     pDataSize,
                                                     pData);

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkMergePipelineCaches(VkPipelineCache dstCache,
                                         uint32_t srcCacheCount,
                                         const VkPipelineCache *pSrcCaches)
{
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkMergePipelineCaches, NULL);

    result = vk_api_ts->driver->MergePipelineCaches(vk_api_ts->driver->device,
                                                    dstCache,
                                                    srcCacheCount,
                                                    pSrcCaches);

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkCreateGraphicsPipelines(VkPipelineCache pipelineCache,
                                             uint32_t createInfoCount,
                                             const yagl_vk_object_name *pipeline_names,
                                             const VkGraphicsPipelineCreateInfo *pCreateInfos)
{
    VkResult result;
    VkPipeline *pipelines = g_malloc(sizeof(*pipelines) * createInfoCount);

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreateGraphicsPipelines, NULL);

    if (pipelines == NULL) {
        result = VK_ERROR_OUT_OF_DEVICE_MEMORY;
        goto exit;
    }

    result = vk_api_ts->driver->CreateGraphicsPipelines(vk_api_ts->driver->device,
                                                        pipelineCache,
                                                        createInfoCount,
                                                        pCreateInfos,
                                                        NULL,
                                                        pipelines);

    if (result == VK_SUCCESS) {
        uint32_t i;

        for (i = 0; i < createInfoCount; i++) {
            yagl_vk_object_add(pipeline_names[i],
                               VK_TO_YAGL_HANDLE_NODISP(pipelines[i]),
                               vk_api_ts->driver->device,
                               yagl_vk_pipeline_destroy);
        }
    }

    g_free(pipelines);

exit:
    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkCreateComputePipelines(VkPipelineCache pipelineCache,
                                            uint32_t createInfoCount,
                                            const yagl_vk_object_name *pipeline_names,
                                            const VkComputePipelineCreateInfo *pCreateInfos)
{
    VkResult result;
    VkPipeline *pipelines = g_malloc(sizeof(*pipelines) * createInfoCount);

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreateComputePipelines, NULL);

    if (pipelines == NULL) {
        result = VK_ERROR_OUT_OF_DEVICE_MEMORY;
        goto exit;
    }

    result = vk_api_ts->driver->CreateComputePipelines(vk_api_ts->driver->device,
                                                       pipelineCache,
                                                       createInfoCount,
                                                       pCreateInfos,
                                                       NULL,
                                                       pipelines);

    if (result == VK_SUCCESS) {
        uint32_t i;

        for (i = 0; i < createInfoCount; i++) {
            yagl_vk_object_add(pipeline_names[i],
                               VK_TO_YAGL_HANDLE_NODISP(pipelines[i]),
                               vk_api_ts->driver->device,
                               yagl_vk_pipeline_destroy);
        }
    }

    g_free(pipelines);

exit:
    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkCreatePipelineLayout(yagl_vk_object_name pipeline_layout_name,
                                          const VkPipelineLayoutCreateInfo *pCreateInfo)
{
    VkResult result;
    VkPipelineLayout pipeline_layout;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreatePipelineLayout, NULL);

    result = vk_api_ts->driver->CreatePipelineLayout(vk_api_ts->driver->device,
                                                     pCreateInfo,
                                                     NULL,
                                                     &pipeline_layout);

    if (result == VK_SUCCESS) {
        yagl_vk_object_add(pipeline_layout_name,
                           VK_TO_YAGL_HANDLE_NODISP(pipeline_layout),
                           vk_api_ts->driver->device,
                           yagl_vk_pipeline_layout_destroy);
    }

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkCreateSampler(yagl_vk_object_name sampler_name,
                                   const VkSamplerCreateInfo *pCreateInfo)
{
    VkResult result;
    VkSampler sampler;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreateSampler, NULL);

    result = vk_api_ts->driver->CreateSampler(vk_api_ts->driver->device,
                                              pCreateInfo,
                                              NULL,
                                              &sampler);

    if (result == VK_SUCCESS) {
        yagl_vk_object_add(sampler_name,
                           VK_TO_YAGL_HANDLE_NODISP(sampler),
                           vk_api_ts->driver->device,
                           yagl_vk_sampler_destroy);
    }

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkCreateDescriptorSetLayout(yagl_vk_object_name layout_name,
                                               const VkDescriptorSetLayoutCreateInfo *pCreateInfo)
{
    VkResult result;
    VkDescriptorSetLayout layout;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreateDescriptorSetLayout, NULL);

    result = vk_api_ts->driver->CreateDescriptorSetLayout(vk_api_ts->driver->device,
                                                          pCreateInfo,
                                                          NULL,
                                                          &layout);

    if (result == VK_SUCCESS) {
        yagl_vk_object_add(layout_name,
                           VK_TO_YAGL_HANDLE_NODISP(layout),
                           vk_api_ts->driver->device,
                           yagl_vk_descriptor_set_layout_destroy);
    }

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkCreateDescriptorPool(yagl_vk_object_name pool_name,
                                          const VkDescriptorPoolCreateInfo *pCreateInfo)
{
    VkResult result;
    VkDescriptorPool pool;
    VkDescriptorPoolCreateInfo fixed_info = *pCreateInfo;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreateDescriptorPool, NULL);

    /*
     * FIXME It is invalid to call vkFreeDescriptorSets() with a pool created
     * without setting VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT. Work
     * it around by forcing this flag.
     */
    fixed_info.flags |= VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;

    result = vk_api_ts->driver->CreateDescriptorPool(vk_api_ts->driver->device,
                                                     &fixed_info,
                                                     NULL,
                                                     &pool);

    if (result == VK_SUCCESS) {
        yagl_vk_pool_add(pool_name,
                         VK_TO_YAGL_HANDLE_NODISP(pool),
                         vk_api_ts->driver->device,
                         yagl_vk_descriptor_pool_destroy);
    }

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkResetDescriptorPool(VkDescriptorPool descriptorPool,
                                         VkDescriptorPoolResetFlags flags)
{
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkResetDescriptorPool, NULL);

    result = vk_api_ts->driver->ResetDescriptorPool(vk_api_ts->driver->device,
                                                    descriptorPool,
                                                    flags);

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkAllocateDescriptorSets(const VkDescriptorSetAllocateInfo *pAllocateInfo,
                                            const yagl_vk_object_name *set_names)
{
    VkResult result;
    VkDescriptorSet *sets;
    uint32_t i;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkAllocateDescriptorSets, NULL);

    sets = g_malloc(pAllocateInfo->descriptorSetCount * sizeof(*sets));

    if (sets == NULL) {
        result = VK_ERROR_OUT_OF_HOST_MEMORY;
        goto exit;
    }

    result = vk_api_ts->driver->AllocateDescriptorSets(vk_api_ts->driver->device,
                                                       pAllocateInfo,
                                                       sets);

    if (result == VK_SUCCESS) {
        for (i = 0; i < pAllocateInfo->descriptorSetCount; i++) {
            yagl_vk_descriptor_set_add(set_names[i],
                                       VK_TO_YAGL_HANDLE_NODISP(sets[i]),
                                       vk_api_ts->driver->device,
                                       pAllocateInfo->descriptorPool,
                                       yagl_vk_descriptor_set_free);
        }
    }

    g_free(sets);

exit:
    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

void yagl_host_vkUpdateDescriptorSets(uint32_t descriptorWriteCount,
                                      const VkWriteDescriptorSet *pDescriptorWrites,
                                      uint32_t descriptorCopyCount,
                                      const VkCopyDescriptorSet *pDescriptorCopies)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkUpdateDescriptorSets, NULL);

    vk_api_ts->driver->UpdateDescriptorSets(vk_api_ts->driver->device,
                                            descriptorWriteCount,
                                            pDescriptorWrites,
                                            descriptorCopyCount,
                                            pDescriptorCopies);

    YAGL_LOG_FUNC_EXIT(NULL);
}

VkResult yagl_host_vkCreateFramebuffer(yagl_vk_object_name framebuffer_name, const VkFramebufferCreateInfo *pCreateInfo)
{
    VkResult result;
    VkFramebuffer framebuffer;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreateFramebuffer, NULL);

    result = vk_api_ts->driver->CreateFramebuffer(vk_api_ts->driver->device,
                                                  pCreateInfo,
                                                  NULL,
                                                  &framebuffer);

    if (result == VK_SUCCESS) {
        yagl_vk_object_add(framebuffer_name,
                           VK_TO_YAGL_HANDLE_NODISP(framebuffer),
                           vk_api_ts->driver->device,
                           yagl_vk_framebuffer_destroy);
    }

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkCreateRenderPass(yagl_vk_object_name render_pass_name, const VkRenderPassCreateInfo *pCreateInfo)
{
    VkResult result;
    VkRenderPass render_pass;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreateRenderPass, NULL);

    result = vk_api_ts->driver->CreateRenderPass(vk_api_ts->driver->device,
                                                 pCreateInfo,
                                                 NULL,
                                                 &render_pass);

    if (result == VK_SUCCESS) {
        yagl_vk_object_add(render_pass_name,
                           VK_TO_YAGL_HANDLE_NODISP(render_pass),
                           vk_api_ts->driver->device,
                           yagl_vk_render_pass_destroy);
    }

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

void yagl_host_vkGetRenderAreaGranularity(VkRenderPass renderPass, VkExtent2D *pGranularity)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkGetRenderAreaGranularity, NULL);

    vk_api_ts->driver->GetRenderAreaGranularity(vk_api_ts->driver->device,
                                                renderPass,
                                                pGranularity);

    YAGL_LOG_FUNC_EXIT(NULL);
}

VkResult yagl_host_vkCreateCommandPool(yagl_vk_object_name pool_name,
                                       const VkCommandPoolCreateInfo *pCreateInfo)
{
    VkResult result;
    VkCommandPool command_pool;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreateCommandPool, NULL);

    result = vk_api_ts->driver->CreateCommandPool(vk_api_ts->driver->device,
                                                  pCreateInfo,
                                                  NULL,
                                                  &command_pool);

    if (result == VK_SUCCESS) {
        yagl_vk_pool_add(pool_name,
                         VK_TO_YAGL_HANDLE_NODISP(command_pool),
                         vk_api_ts->driver->device,
                         yagl_vk_command_pool_destroy);
    }

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkResetCommandPool(VkCommandPool commandPool,
                                      VkCommandPoolResetFlags flags)
{
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkResetCommandPool, NULL);

    result = vk_api_ts->driver->ResetCommandPool(vk_api_ts->driver->device,
                                                 commandPool, flags);

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkAllocateCommandBuffers(const VkCommandBufferAllocateInfo *info,
                                            const yagl_vk_object_name *cmd_names)
{
    VkResult result;
    VkCommandBuffer *cmds;
    uint32_t i;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkAllocateCommandBuffers, NULL);

    cmds = g_malloc(info->commandBufferCount * sizeof(*cmds));

    if (cmds == NULL) {
        result = VK_ERROR_OUT_OF_HOST_MEMORY;
        goto exit;
    }

    result = vk_api_ts->driver->AllocateCommandBuffers(vk_api_ts->driver->device,
                                                       info,
                                                       cmds);

    if (result == VK_SUCCESS) {
        for (i = 0; i < info->commandBufferCount; i++) {
            yagl_vk_command_buffer_add(cmd_names[i],
                                       VK_TO_YAGL_HANDLE(cmds[i]),
                                       vk_api_ts->driver->device,
                                       info->commandPool,
                                       yagl_vk_command_buffer_free);
        }
    }

    g_free(cmds);

exit:
    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

void yagl_host_vkBeginCommandBuffer(VkCommandBuffer commandBuffer,
                                    const VkCommandBufferBeginInfo *info)
{
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkBeginCommandBuffer, NULL);

    result = vk_api_ts->driver->BeginCommandBuffer(commandBuffer, info);

    if (result != VK_SUCCESS) {
        YAGL_LOG_ERROR("vkBeginCommandBuffer failed");
    }

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkEndCommandBuffer(VkCommandBuffer commandBuffer)
{
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkEndCommandBuffer, NULL);

    result = vk_api_ts->driver->EndCommandBuffer(commandBuffer);

    if (result != VK_SUCCESS) {
        YAGL_LOG_ERROR("vkEndCommandBuffer failed");
    }

    YAGL_LOG_FUNC_EXIT(NULL);
}

VkResult yagl_host_vkResetCommandBuffer(VkCommandBuffer commandBuffer,
                                        VkCommandBufferResetFlags flags)
{
    VkResult result;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkResetCommandBuffer, NULL);

    result = vk_api_ts->driver->ResetCommandBuffer(commandBuffer, flags);

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

void yagl_host_vkCmdBindPipeline(VkCommandBuffer commandBuffer, VkPipelineBindPoint pipelineBindPoint, VkPipeline pipeline)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdBindPipeline, NULL);

    vk_api_ts->driver->CmdBindPipeline(commandBuffer, pipelineBindPoint, pipeline);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdSetViewport(VkCommandBuffer commandBuffer, uint32_t firstViewport, uint32_t viewportCount, const VkViewport *pViewports)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdSetViewport, NULL);

    vk_api_ts->driver->CmdSetViewport(commandBuffer, firstViewport, viewportCount, pViewports);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdSetScissor(VkCommandBuffer commandBuffer, uint32_t firstScissor, uint32_t scissorCount, const VkRect2D *pScissors)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdSetScissor, NULL);

    vk_api_ts->driver->CmdSetScissor(commandBuffer, firstScissor, scissorCount, pScissors);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdSetLineWidth(VkCommandBuffer commandBuffer, float lineWidth)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdSetLineWidth, NULL);

    vk_api_ts->driver->CmdSetLineWidth(commandBuffer, lineWidth);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdSetDepthBias(VkCommandBuffer commandBuffer, float depthBiasConstantFactor, float depthBiasClamp, float depthBiasSlopeFactor)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdSetDepthBias, NULL);

    vk_api_ts->driver->CmdSetDepthBias(commandBuffer, depthBiasConstantFactor, depthBiasClamp, depthBiasSlopeFactor);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdSetBlendConstants(VkCommandBuffer commandBuffer, const float blendConstants[4])
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdSetBlendConstants, NULL);

    vk_api_ts->driver->CmdSetBlendConstants(commandBuffer, blendConstants);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdSetDepthBounds(VkCommandBuffer commandBuffer, float minDepthBounds, float maxDepthBounds)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdSetDepthBounds, NULL);

    vk_api_ts->driver->CmdSetDepthBounds(commandBuffer, minDepthBounds, maxDepthBounds);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdSetStencilCompareMask(VkCommandBuffer commandBuffer, VkStencilFaceFlags faceMask, uint32_t compareMask)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdSetStencilCompareMask, NULL);

    vk_api_ts->driver->CmdSetStencilCompareMask(commandBuffer, faceMask, compareMask);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdSetStencilWriteMask(VkCommandBuffer commandBuffer, VkStencilFaceFlags faceMask, uint32_t writeMask)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdSetStencilWriteMask, NULL);

    vk_api_ts->driver->CmdSetStencilWriteMask(commandBuffer, faceMask, writeMask);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdSetStencilReference(VkCommandBuffer commandBuffer, VkStencilFaceFlags faceMask, uint32_t reference)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdSetStencilReference, NULL);

    vk_api_ts->driver->CmdSetStencilReference(commandBuffer, faceMask, reference);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdBindDescriptorSets(VkCommandBuffer commandBuffer, VkPipelineBindPoint pipelineBindPoint, VkPipelineLayout layout, uint32_t firstSet, uint32_t descriptorSetCount, const VkDescriptorSet *pDescriptorSets, uint32_t dynamicOffsetCount, const uint32_t *pDynamicOffsets)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdBindDescriptorSets, NULL);

    vk_api_ts->driver->CmdBindDescriptorSets(commandBuffer, pipelineBindPoint, layout, firstSet, descriptorSetCount, pDescriptorSets, dynamicOffsetCount, pDynamicOffsets);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdBindIndexBuffer(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, VkIndexType indexType)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdBindIndexBuffer, NULL);

    vk_api_ts->driver->CmdBindIndexBuffer(commandBuffer, buffer, offset, indexType);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdBindVertexBuffers(VkCommandBuffer commandBuffer, uint32_t firstBinding, uint32_t bindingCount, const VkBuffer *pBuffers, const VkDeviceSize *pOffsets)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdBindVertexBuffers, NULL);

    vk_api_ts->driver->CmdBindVertexBuffers(commandBuffer, firstBinding, bindingCount, pBuffers, pOffsets);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdDraw(VkCommandBuffer commandBuffer, uint32_t vertexCount, uint32_t instanceCount, uint32_t firstVertex, uint32_t firstInstance)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdDraw, NULL);

    vk_api_ts->driver->CmdDraw(commandBuffer, vertexCount, instanceCount, firstVertex, firstInstance);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdDrawIndexed(VkCommandBuffer commandBuffer, uint32_t indexCount, uint32_t instanceCount, uint32_t firstIndex, int32_t vertexOffset, uint32_t firstInstance)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdDrawIndexed, NULL);

    vk_api_ts->driver->CmdDrawIndexed(commandBuffer, indexCount, instanceCount, firstIndex, vertexOffset, firstInstance);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdDrawIndirect(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, uint32_t drawCount, uint32_t stride)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdDrawIndirect, NULL);

    vk_api_ts->driver->CmdDrawIndirect(commandBuffer, buffer, offset, drawCount, stride);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdDrawIndexedIndirect(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, uint32_t drawCount, uint32_t stride)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdDrawIndexedIndirect, NULL);

    vk_api_ts->driver->CmdDrawIndexedIndirect(commandBuffer, buffer, offset, drawCount, stride);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdDispatch(VkCommandBuffer commandBuffer, uint32_t x, uint32_t y, uint32_t z)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdDispatch, NULL);

    vk_api_ts->driver->CmdDispatch(commandBuffer, x, y, z);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdDispatchIndirect(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdDispatchIndirect, NULL);

    vk_api_ts->driver->CmdDispatchIndirect(commandBuffer, buffer, offset);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdCopyBuffer(VkCommandBuffer commandBuffer, VkBuffer srcBuffer, VkBuffer dstBuffer, uint32_t regionCount, const VkBufferCopy *pRegions)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdCopyBuffer, NULL);

    vk_api_ts->driver->CmdCopyBuffer(commandBuffer, srcBuffer, dstBuffer, regionCount, pRegions);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdCopyImage(VkCommandBuffer commandBuffer, VkImage srcImage, VkImageLayout srcImageLayout, VkImage dstImage, VkImageLayout dstImageLayout, uint32_t regionCount, const VkImageCopy *pRegions)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdCopyImage, NULL);

    vk_api_ts->driver->CmdCopyImage(commandBuffer, srcImage, srcImageLayout, dstImage, dstImageLayout, regionCount, pRegions);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdBlitImage(VkCommandBuffer commandBuffer, VkImage srcImage, VkImageLayout srcImageLayout, VkImage dstImage, VkImageLayout dstImageLayout, uint32_t regionCount, const VkImageBlit *pRegions, VkFilter filter)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdBlitImage, NULL);

    vk_api_ts->driver->CmdBlitImage(commandBuffer, srcImage, srcImageLayout, dstImage, dstImageLayout, regionCount, pRegions, filter);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdCopyBufferToImage(VkCommandBuffer commandBuffer, VkBuffer srcBuffer, VkImage dstImage, VkImageLayout dstImageLayout, uint32_t regionCount, const VkBufferImageCopy *pRegions)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdCopyBufferToImage, NULL);

    vk_api_ts->driver->CmdCopyBufferToImage(commandBuffer, srcBuffer, dstImage, dstImageLayout, regionCount, pRegions);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdCopyImageToBuffer(VkCommandBuffer commandBuffer, VkImage srcImage, VkImageLayout srcImageLayout, VkBuffer dstBuffer, uint32_t regionCount, const VkBufferImageCopy *pRegions)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdCopyImageToBuffer, NULL);

    vk_api_ts->driver->CmdCopyImageToBuffer(commandBuffer, srcImage, srcImageLayout, dstBuffer, regionCount, pRegions);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdUpdateBuffer(VkCommandBuffer commandBuffer, VkBuffer dstBuffer, VkDeviceSize dstOffset, VkDeviceSize dataSize, const void *pData)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdUpdateBuffer, NULL);

    vk_api_ts->driver->CmdUpdateBuffer(commandBuffer, dstBuffer, dstOffset, dataSize, pData);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdFillBuffer(VkCommandBuffer commandBuffer, VkBuffer dstBuffer, VkDeviceSize dstOffset, VkDeviceSize size, uint32_t data)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdFillBuffer, NULL);

    vk_api_ts->driver->CmdFillBuffer(commandBuffer, dstBuffer, dstOffset, size, data);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdClearColorImage(VkCommandBuffer commandBuffer, VkImage image, VkImageLayout imageLayout, const VkClearColorValue *pColor, uint32_t rangeCount, const VkImageSubresourceRange *pRanges)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdClearColorImage, NULL);

    vk_api_ts->driver->CmdClearColorImage(commandBuffer, image, imageLayout, pColor, rangeCount, pRanges);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdClearDepthStencilImage(VkCommandBuffer commandBuffer, VkImage image, VkImageLayout imageLayout, const VkClearDepthStencilValue *pDepthStencil, uint32_t rangeCount, const VkImageSubresourceRange *pRanges)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdClearDepthStencilImage, NULL);

    vk_api_ts->driver->CmdClearDepthStencilImage(commandBuffer, image, imageLayout, pDepthStencil, rangeCount, pRanges);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdClearAttachments(VkCommandBuffer commandBuffer, uint32_t attachmentCount, const VkClearAttachment *pAttachments, uint32_t rectCount, const VkClearRect *pRects)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdClearAttachments, NULL);

    vk_api_ts->driver->CmdClearAttachments(commandBuffer, attachmentCount, pAttachments, rectCount, pRects);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdResolveImage(VkCommandBuffer commandBuffer, VkImage srcImage, VkImageLayout srcImageLayout, VkImage dstImage, VkImageLayout dstImageLayout, uint32_t regionCount, const VkImageResolve *pRegions)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdResolveImage, NULL);

    vk_api_ts->driver->CmdResolveImage(commandBuffer, srcImage, srcImageLayout, dstImage, dstImageLayout, regionCount, pRegions);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdSetEvent(VkCommandBuffer commandBuffer, VkEvent event, VkPipelineStageFlags stageMask)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdSetEvent, NULL);

    vk_api_ts->driver->CmdSetEvent(commandBuffer, event, stageMask);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdResetEvent(VkCommandBuffer commandBuffer, VkEvent event, VkPipelineStageFlags stageMask)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdResetEvent, NULL);

    vk_api_ts->driver->CmdResetEvent(commandBuffer, event, stageMask);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdWaitEvents(VkCommandBuffer commandBuffer, uint32_t eventCount, const VkEvent *pEvents, VkPipelineStageFlags srcStageMask, VkPipelineStageFlags dstStageMask, uint32_t memoryBarrierCount, const VkMemoryBarrier *pMemoryBarriers, uint32_t bufferMemoryBarrierCount, const VkBufferMemoryBarrier *pBufferMemoryBarriers, uint32_t imageMemoryBarrierCount, const VkImageMemoryBarrier *pImageMemoryBarriers)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdWaitEvents, NULL);

    vk_api_ts->driver->CmdWaitEvents(commandBuffer, eventCount, pEvents, srcStageMask, dstStageMask, memoryBarrierCount, pMemoryBarriers, bufferMemoryBarrierCount, pBufferMemoryBarriers, imageMemoryBarrierCount, pImageMemoryBarriers);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdPipelineBarrier(VkCommandBuffer commandBuffer, VkPipelineStageFlags srcStageMask, VkPipelineStageFlags dstStageMask, VkDependencyFlags dependencyFlags, uint32_t memoryBarrierCount, const VkMemoryBarrier *pMemoryBarriers, uint32_t bufferMemoryBarrierCount, const VkBufferMemoryBarrier *pBufferMemoryBarriers, uint32_t imageMemoryBarrierCount, const VkImageMemoryBarrier *pImageMemoryBarriers)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdPipelineBarrier, NULL);

    vk_api_ts->driver->CmdPipelineBarrier(commandBuffer, srcStageMask, dstStageMask, dependencyFlags, memoryBarrierCount, pMemoryBarriers, bufferMemoryBarrierCount, pBufferMemoryBarriers, imageMemoryBarrierCount, pImageMemoryBarriers);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdBeginQuery(VkCommandBuffer commandBuffer, VkQueryPool queryPool, uint32_t query, VkQueryControlFlags flags)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdBeginQuery, NULL);

    vk_api_ts->driver->CmdBeginQuery(commandBuffer, queryPool, query, flags);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdEndQuery(VkCommandBuffer commandBuffer, VkQueryPool queryPool, uint32_t query)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdEndQuery, NULL);

    vk_api_ts->driver->CmdEndQuery(commandBuffer, queryPool, query);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdResetQueryPool(VkCommandBuffer commandBuffer, VkQueryPool queryPool, uint32_t firstQuery, uint32_t queryCount)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdResetQueryPool, NULL);

    vk_api_ts->driver->CmdResetQueryPool(commandBuffer, queryPool, firstQuery, queryCount);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdWriteTimestamp(VkCommandBuffer commandBuffer, VkPipelineStageFlagBits pipelineStage, VkQueryPool queryPool, uint32_t query)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdWriteTimestamp, NULL);

    vk_api_ts->driver->CmdWriteTimestamp(commandBuffer, pipelineStage, queryPool, query);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdCopyQueryPoolResults(VkCommandBuffer commandBuffer, VkQueryPool queryPool, uint32_t firstQuery, uint32_t queryCount, VkBuffer dstBuffer, VkDeviceSize dstOffset, VkDeviceSize stride, VkQueryResultFlags flags)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdCopyQueryPoolResults, NULL);

    vk_api_ts->driver->CmdCopyQueryPoolResults(commandBuffer, queryPool, firstQuery, queryCount, dstBuffer, dstOffset, stride, flags);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdPushConstants(VkCommandBuffer commandBuffer, VkPipelineLayout layout, VkShaderStageFlags stageFlags, uint32_t offset, uint32_t size, const void *pValues)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdPushConstants, NULL);

    vk_api_ts->driver->CmdPushConstants(commandBuffer, layout, stageFlags, offset, size, pValues);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdBeginRenderPass(VkCommandBuffer commandBuffer, const VkRenderPassBeginInfo *pRenderPassBegin, VkSubpassContents contents)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdBeginRenderPass, NULL);

    vk_api_ts->driver->CmdBeginRenderPass(commandBuffer, pRenderPassBegin, contents);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdNextSubpass(VkCommandBuffer commandBuffer, VkSubpassContents contents)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdNextSubpass, NULL);

    vk_api_ts->driver->CmdNextSubpass(commandBuffer, contents);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdEndRenderPass(VkCommandBuffer commandBuffer)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdEndRenderPass, NULL);

    vk_api_ts->driver->CmdEndRenderPass(commandBuffer);

    YAGL_LOG_FUNC_EXIT(NULL);
}

void yagl_host_vkCmdExecuteCommands(VkCommandBuffer commandBuffer, uint32_t commandBufferCount, const VkCommandBuffer *pCommandBuffers)
{
    YAGL_LOG_FUNC_ENTER(yagl_host_vkCmdExecuteCommands, NULL);

    vk_api_ts->driver->CmdExecuteCommands(commandBuffer, commandBufferCount, pCommandBuffers);

    YAGL_LOG_FUNC_EXIT(NULL);
}

/*
 * Vulkan WSI.
 * @{
 */

static bool yagl_vk_memory_type_from_properties(const VkPhysicalDeviceMemoryProperties *props,
                                                uint32_t type_bits,
                                                VkFlags reqs_mask,
                                                uint32_t *type_idx)
{
    uint32_t i;

    for (i = 0; i < props->memoryTypeCount; i++) {
        if (type_bits & (1 << i)) {
            if ((props->memoryTypes[i].propertyFlags & reqs_mask) == reqs_mask) {
                *type_idx = i;
                return true;
            }
        }
    }

    return false;
}

static VkResult yagl_vk_create_backed_image(VkDevice device,
                                            const VkImageCreateInfo *pCreateInfo,
                                            VkFlags reqs_mask,
                                            VkImage *pImage,
                                            VkDeviceMemory *pMemory)
{
    VkResult result;
    VkMemoryRequirements reqs;
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;

    VkMemoryAllocateInfo allocate_info = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .pNext = NULL,
        .allocationSize = 0,
        .memoryTypeIndex = 0,
    };

    YAGL_LOG_FUNC_SET(yagl_vk_create_backed_image);

    result = vk_api_ts->driver->CreateImage(device, pCreateInfo, NULL, &image);

    if (result != VK_SUCCESS) {
        YAGL_LOG_ERROR("vkCreateImage failed: %d", result);
        goto fail;
    }

    vk_api_ts->driver->GetImageMemoryRequirements(device, image, &reqs);
    allocate_info.allocationSize = reqs.size;

    if (!yagl_vk_memory_type_from_properties(&vk_api_ts->driver->pdev_mem_props,
                                             reqs.memoryTypeBits,
                                             reqs_mask,
                                             &allocate_info.memoryTypeIndex)) {
        YAGL_LOG_ERROR("yagl_vk_memory_type_from_properties failed");
        result = VK_ERROR_OUT_OF_DEVICE_MEMORY;
        goto fail;
    }

    result = vk_api_ts->driver->AllocateMemory(device,
                                               &allocate_info,
                                               NULL,
                                               &memory);

    if (result != VK_SUCCESS) {
        YAGL_LOG_ERROR("vkAllocateMemory failed: %d", result);
        goto fail;
    }

    result = vk_api_ts->driver->BindImageMemory(device, image, memory, 0);

    if (result != VK_SUCCESS) {
        YAGL_LOG_ERROR("vkBindImageMemory failed: %d", result);
        goto fail;
    }

    *pImage = image;
    *pMemory = memory;

    return result;

fail:
    if (image != VK_NULL_HANDLE) {
        vk_api_ts->driver->DestroyImage(device, image, NULL);
    }

    if (memory != VK_NULL_HANDLE) {
        vk_api_ts->driver->FreeMemory(device, memory, NULL);
    }

    return result;
}

static VkResult yagl_vk_dump_to_surface(VkImage image,
                                        VkDeviceMemory memory,
                                        struct winsys_surface *sfc)
{
    VkResult result;
    VkSubresourceLayout layout;
    void *map_ptr;

    VkImageSubresource image_subresource = {
        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
        .mipLevel = 0,
        .arrayLayer = 0,
    };

    YAGL_LOG_FUNC_SET(yagl_vk_dump_to_surface);

    result = vk_api_ts->driver->MapMemory(vk_api_ts->driver->device,
                                          memory,
                                          0,
                                          VK_WHOLE_SIZE,
                                          0,
                                          &map_ptr);

    if (result != VK_SUCCESS) {
        YAGL_LOG_ERROR("vkMapMemory failed: %d", result);
        return result;
    }

    vk_api_ts->driver->GetImageSubresourceLayout(vk_api_ts->driver->device,
                                                 image,
                                                 &image_subresource,
                                                 &layout);

    map_ptr += layout.offset;

    /*
     * FIXME Should we check for e.g. rowPitch?
     */
    sfc->draw_pixels_scaled(sfc, map_ptr, layout.rowPitch / 4, sfc->height);

    vk_api_ts->driver->UnmapMemory(vk_api_ts->driver->device, memory);

    return result;
}

static void yagl_vk_do_blit(VkCommandBuffer cmd,
                            VkImage src_image,
                            VkImage dst_image,
                            uint32_t width,
                            uint32_t height)
{
    VkImageCopy copy_region = {
        .srcSubresource = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .mipLevel = 0,
            .baseArrayLayer = 0,
            .layerCount = 1,
        },
        .srcOffset = (VkOffset3D) { 0, 0, 0 },
        .dstSubresource = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .mipLevel = 0,
            .baseArrayLayer = 0,
            .layerCount = 1,
        },
        .dstOffset = (VkOffset3D) { 0, 0, 0 },
        .extent = (VkExtent3D) { width, height, 1 }
    };

    /*
     * Transition src image layout from VK_IMAGE_LAYOUT_GENERAL to
     * VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL.
     */
    VkImageMemoryBarrier src_barrier = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .pNext = NULL,
        .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT |
                         VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
        .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT,
        .oldLayout = VK_IMAGE_LAYOUT_GENERAL,
        .newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = src_image,
        .subresourceRange = {
           .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
           .baseMipLevel = 0,
           .levelCount = 1,
           .baseArrayLayer = 0,
           .layerCount = 1,
        },
    };

    /*
     * Transition dst image layout from VK_IMAGE_LAYOUT_UNDEFINED to
     * VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL.
     */
    VkImageMemoryBarrier dst_barrier = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .pNext = NULL,
        .srcAccessMask = 0,
        .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
        .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = dst_image,
        .subresourceRange = {
           .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
           .baseMipLevel = 0,
           .levelCount = 1,
           .baseArrayLayer = 0,
           .layerCount = 1,
        },
    };

    /*
     * Restore the src image layout to what it was before.
     */
    VkImageMemoryBarrier src_restore_barrier = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .pNext = NULL,
        .srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT,
        .dstAccessMask = 0,
        .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        .newLayout = VK_IMAGE_LAYOUT_GENERAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = src_image,
        .subresourceRange = {
           .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
           .baseMipLevel = 0,
           .levelCount = 1,
           .baseArrayLayer = 0,
           .layerCount = 1,
        },
    };

    /*
     * The dst image needs to be transitioned from the optimal copy layout
     * to the layout we can read with the CPU.
     */
    VkImageMemoryBarrier dst_restore_barrier = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .pNext = NULL,
        .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
        .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT |
                         VK_ACCESS_HOST_READ_BIT,
        .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .newLayout = VK_IMAGE_LAYOUT_GENERAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = dst_image,
        .subresourceRange = {
           .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
           .baseMipLevel = 0,
           .levelCount = 1,
           .baseArrayLayer = 0,
           .layerCount = 1,
        },
    };

    vk_api_ts->driver->CmdPipelineBarrier(cmd,
                                          VK_PIPELINE_STAGE_TRANSFER_BIT,
                                          VK_PIPELINE_STAGE_TRANSFER_BIT,
                                          0,
                                          0, NULL,
                                          0, NULL,
                                          1, &src_barrier);

    vk_api_ts->driver->CmdPipelineBarrier(cmd,
                                          VK_PIPELINE_STAGE_TRANSFER_BIT,
                                          VK_PIPELINE_STAGE_TRANSFER_BIT,
                                          0,
                                          0, NULL,
                                          0, NULL,
                                          1, &dst_barrier);


    vk_api_ts->driver->CmdCopyImage(cmd,
                                    src_image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                    dst_image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                    1, &copy_region);

    vk_api_ts->driver->CmdPipelineBarrier(cmd,
                                          VK_PIPELINE_STAGE_TRANSFER_BIT,
                                          VK_PIPELINE_STAGE_TRANSFER_BIT,
                                          0,
                                          0, NULL,
                                          0, NULL,
                                          1, &src_restore_barrier);

    vk_api_ts->driver->CmdPipelineBarrier(cmd,
                                          VK_PIPELINE_STAGE_TRANSFER_BIT,
                                          VK_PIPELINE_STAGE_TRANSFER_BIT,
                                          0,
                                          0, NULL,
                                          0, NULL,
                                          1, &dst_restore_barrier);
}

static VkResult yagl_vk_prepare_staging_image(struct yagl_vk_presentable_image *image,
                                              VkCommandBuffer *cmd_ptr,
                                              VkImage *staging_image_ptr,
                                              VkDeviceMemory *staging_memory_ptr)
{
    VkResult result;
    VkCommandBuffer cmd;
    VkImage staging_image;
    VkDeviceMemory staging_memory;
    VkFlags mem_reqs = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                       VK_MEMORY_PROPERTY_HOST_COHERENT_BIT |
                       VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
    struct yagl_vk_driver *driver = vk_api_ts->driver;

    VkCommandBufferAllocateInfo cmd_alloc_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .pNext = NULL,
        .commandPool = driver->cmd_pool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1,
    };

    VkCommandBufferBeginInfo cmd_begin_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .pNext = NULL,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
        .pInheritanceInfo = NULL,
    };

    VkImageCreateInfo staging_info = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = VK_FORMAT_B8G8R8A8_UNORM,
        .extent = (VkExtent3D) { image->sfc->width, image->sfc->height, 1 },
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_LINEAR,
        .usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };

    YAGL_LOG_FUNC_SET(yagl_vk_prepare_staging_image);

retry:
    /*
     * First, try to create host-visible + coherent + cached staging image to
     * achieve better performance. Fallback to host-visible + coherent if
     * failed.
     */
    result = yagl_vk_create_backed_image(vk_api_ts->driver->device,
                                         &staging_info,
                                         mem_reqs,
                                         &staging_image,
                                         &staging_memory);

    if ((result == VK_ERROR_OUT_OF_DEVICE_MEMORY) &&
        (mem_reqs & VK_MEMORY_PROPERTY_HOST_CACHED_BIT)) {
        mem_reqs &= ~VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
        goto retry;
    }

    if (result != VK_SUCCESS) {
        YAGL_LOG_ERROR("yagl_vk_create_backed_image failed: %d", result);
        goto fail;
    }

    result = driver->AllocateCommandBuffers(driver->device,
                                            &cmd_alloc_info,
                                            &cmd);

    if (result != VK_SUCCESS) {
        YAGL_LOG_ERROR("vkAllocateCommandBuffers failed: %d", result);
        goto fail;
    }

    result = driver->BeginCommandBuffer(cmd, &cmd_begin_info);

    if (result != VK_SUCCESS) {
        YAGL_LOG_ERROR("vkBeginCommandBuffer failed: %d", result);
        goto fail;
    }

    yagl_vk_do_blit(cmd,
                    YAGL_TO_VK_HANDLE_NODISP(VkImage, image->base.handle),
                    staging_image,
                    image->sfc->width,
                    image->sfc->height);

    result = driver->EndCommandBuffer(cmd);

    if (result != VK_SUCCESS) {
        YAGL_LOG_ERROR("vkEndCommandBuffer failed: %d", result);
        goto fail;
    }

    *cmd_ptr = cmd;
    *staging_image_ptr = staging_image;
    *staging_memory_ptr = staging_memory;

    return result;

fail:
    if (cmd != VK_NULL_HANDLE) {
        driver->FreeCommandBuffers(driver->device, driver->cmd_pool, 1, &cmd);
    }

    if (staging_image != VK_NULL_HANDLE) {
        vk_api_ts->driver->DestroyImage(driver->device, staging_image, NULL);
    }

    if (staging_memory != VK_NULL_HANDLE) {
        vk_api_ts->driver->FreeMemory(driver->device, staging_memory, NULL);
    }

    return result;
}

VkResult yagl_host_vkCreatePresentableImageYAGL(yagl_vk_object_name image_name, const VkImageCreateInfo *pCreateInfo, yagl_winsys_id surface_id)
{
    VkResult result;
    VkImage image;
    VkDeviceMemory memory;
    struct winsys_surface *sfc;

    YAGL_LOG_FUNC_ENTER(yagl_host_vkCreatePresentableImageYAGL, NULL);

    sfc = vk_api_ts->driver->wsi->acquire_surface(vk_api_ts->driver->wsi,
                                                  surface_id);

    if (sfc == NULL) {
        YAGL_LOG_ERROR("acquire_surface(%u) failed", surface_id);
        result = VK_ERROR_SURFACE_LOST_KHR;
        goto out;
    }

    /*
     * FIXME Perhaps we should check this on target.
     */
    if ((sfc->width != pCreateInfo->extent.width) ||
        (sfc->height != pCreateInfo->extent.height) ||
        (pCreateInfo->format != VK_FORMAT_B8G8R8A8_UNORM)) {
        result = VK_ERROR_FORMAT_NOT_SUPPORTED;
        goto out_release;
    }

    result = yagl_vk_create_backed_image(vk_api_ts->driver->device,
                                         pCreateInfo,
                                         0, /* no special memory requirements */
                                         &image,
                                         &memory);

    if (result == VK_SUCCESS) {
        /*
         * Surface is now owned by yagl_vk_presentable_image object.
         */
        yagl_vk_presentable_image_add(image_name,
                                      VK_TO_YAGL_HANDLE_NODISP(image),
                                      vk_api_ts->driver->device,
                                      memory,
                                      sfc,
                                      yagl_vk_presentable_image_destroy);
    }

out_release:
    sfc->release(sfc);

out:
    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkAcquireNextImageYAGL(yagl_vk_object_name image_name, VkSemaphore semaphore, VkFence fence)
{
    VkResult result;

    VkSubmitInfo submit_info = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .pNext = NULL,
        .waitSemaphoreCount = 0,
        .pWaitSemaphores = NULL,
        .pWaitDstStageMask = NULL,
        .commandBufferCount = 0,
        .pCommandBuffers = NULL,
        .signalSemaphoreCount = 1,
        .pSignalSemaphores = &semaphore,
    };

    YAGL_LOG_FUNC_ENTER(yagl_host_vkAcquireNextImageYAGL, NULL);

    /*
     * This is actaully a no-op. Here we just need to signal the given semaphore
     * and fence.
     */
    result = vk_api_ts->driver->QueueSubmit(vk_api_ts->driver->queue,
                                            1, &submit_info,
                                            fence);

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

VkResult yagl_host_vkQueuePresentYAGL(uint32_t waitSemaphoreCount, const VkSemaphore *pWaitSemaphores, yagl_vk_object_name image_name)
{
    VkResult result;
    uint32_t i;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    struct {
        VkImage image;
        VkDeviceMemory memory;
    } staging = {
        VK_NULL_HANDLE,
        VK_NULL_HANDLE,
    };
    struct yagl_vk_driver *driver = vk_api_ts->driver;
    struct yagl_vk_presentable_image *image =
        (struct yagl_vk_presentable_image *)yagl_vk_object_get(image_name);
    VkPipelineStageFlags *stage_flags =
        g_malloc(sizeof(*stage_flags) * waitSemaphoreCount);

    VkSubmitInfo submit_info = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .pNext = NULL,
        .waitSemaphoreCount = waitSemaphoreCount,
        .pWaitSemaphores = pWaitSemaphores,
        .pWaitDstStageMask = stage_flags,
        .commandBufferCount = 0,
        .pCommandBuffers = NULL,
        .signalSemaphoreCount = 0,
        .pSignalSemaphores = NULL,
    };

    YAGL_LOG_FUNC_ENTER(yagl_host_vkQueuePresentYAGL, NULL);

    if (!image->sfc->draw_vulkan_image) {
        result = yagl_vk_prepare_staging_image(image,
                                               &cmd,
                                               &staging.image,
                                               &staging.memory);

        if (result != VK_SUCCESS) {
            YAGL_LOG_ERROR("yagl_vk_prepare_staging_image failed: %d", result);
            goto out;
        }

        submit_info.commandBufferCount = 1;
        submit_info.pCommandBuffers = &cmd;
    }

    for (i = 0; i < waitSemaphoreCount; i++) {
        stage_flags[i] = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    }

    result = driver->QueueSubmit(driver->queue,
                                 1, &submit_info,
                                 VK_NULL_HANDLE);

    if (result != VK_SUCCESS) {
        YAGL_LOG_ERROR("QueueSubmit failed: %d", result);
        goto out;
    }

    result = driver->QueueWaitIdle(driver->queue);

    if (result != VK_SUCCESS) {
        YAGL_LOG_ERROR("QueueWaitIdle failed: %d", result);
        goto out;
    }

    if (image->sfc->draw_vulkan_image) {
        uint64_t vk_image =
            (uint64_t)YAGL_TO_VK_HANDLE_NODISP(VkImage, image->base.handle);

        image->sfc->draw_vulkan_image(image->sfc, vk_image);
    } else {
        result = yagl_vk_dump_to_surface(staging.image,
                                         staging.memory,
                                         image->sfc);

        if (result != VK_SUCCESS) {
            YAGL_LOG_ERROR("yagl_vk_dump_to_surface failed: %d", result);
            goto out;
        }
    }

out:
    g_free(stage_flags);

    if (staging.image != VK_NULL_HANDLE) {
        vk_api_ts->driver->DestroyImage(driver->device, staging.image, NULL);
    }

    if (staging.memory != VK_NULL_HANDLE) {
        vk_api_ts->driver->FreeMemory(driver->device, staging.memory, NULL);
    }

    if (cmd != VK_NULL_HANDLE) {
        driver->FreeCommandBuffers(driver->device, driver->cmd_pool, 1, &cmd);
    }

    YAGL_LOG_FUNC_EXIT(NULL);

    return result;
}

/*
 * @}
 */

/*
 * @}
 */
