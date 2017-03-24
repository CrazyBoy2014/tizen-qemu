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
 * @}
 */

/*
 * Vulkan object destructors.
 * @{
 */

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
