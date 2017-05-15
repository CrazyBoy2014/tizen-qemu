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

#ifndef _QEMU_YAGL_HOST_VK_CALLS_H
#define _QEMU_YAGL_HOST_VK_CALLS_H

#include "vulkan/vulkan.h"
#include "yagl_types.h"

struct yagl_api;

struct yagl_api_ps *yagl_host_vk_process_init(struct yagl_api *api);

void yagl_host_vkDeleteObjects(uint32_t objectCount, const yagl_vk_object_name *objects);
void yagl_host_vkGetPhysicalDeviceProperties(VkPhysicalDeviceProperties *pProperties);
void yagl_host_vkGetPhysicalDeviceFeatures(VkPhysicalDeviceFeatures *pFeatures);
void yagl_host_vkGetPhysicalDeviceFormatProperties(VkFormat format, VkFormatProperties *pFormatProperties);
VkResult yagl_host_vkGetPhysicalDeviceImageFormatProperties(VkFormat format, VkImageType type, VkImageTiling tiling, VkImageUsageFlags usage, VkImageCreateFlags flags, VkImageFormatProperties *pImageFormatProperties);
void yagl_host_vkGetPhysicalDeviceMemoryProperties(VkPhysicalDeviceMemoryProperties *pMemoryProperties);
VkResult yagl_host_vkQueueSubmit(uint32_t submitCount, const VkSubmitInfo *pSubmits, VkFence fence);
VkResult yagl_host_vkQueueWaitIdle(void);
void yagl_host_vkGetImageSparseMemoryRequirements(VkImage image, uint32_t *pSparseMemoryRequirementCount, VkSparseImageMemoryRequirements *pSparseMemoryRequirements);
void yagl_host_vkGetPhysicalDeviceSparseImageFormatProperties(VkPhysicalDevice physicalDevice, VkFormat format, VkImageType type, VkSampleCountFlagBits samples, VkImageUsageFlags usage, VkImageTiling tiling, uint32_t *pPropertyCount, VkSparseImageFormatProperties *pProperties);
VkResult yagl_host_vkQueueBindSparse(uint32_t bindInfoCount, const VkBindSparseInfo *pBindInfo, VkFence fence);
VkResult yagl_host_vkCreateFence(yagl_vk_object_name fence_name, const VkFenceCreateInfo *pCreateInfo);
VkResult yagl_host_vkResetFences(uint32_t fenceCount, const VkFence *pFences);
VkResult yagl_host_vkWaitForFences(uint32_t fenceCount, const VkFence *pFences, VkBool32 waitAll, uint64_t timeout);
VkResult yagl_host_vkAllocateMemory(yagl_vk_object_name name, const VkMemoryAllocateInfo *pAllocateInfo);
VkResult yagl_host_vkFlushMappedMemoryRanges(VkDeviceMemory memory, uint32_t memoryRangeCount, const VkDeviceSize *pMemoryRanges, VkDeviceSize memorySize, const void *pMemory);
VkResult yagl_host_vkInvalidateMappedMemoryRanges(VkDeviceMemory memory, uint32_t memoryRangeCount, const VkDeviceSize *pMemoryRanges, VkDeviceSize memorySize, void *pMemory);
void yagl_host_vkGetImageMemoryRequirements(VkImage image, VkMemoryRequirements *pMemoryRequirements);
void yagl_host_vkGetBufferMemoryRequirements(VkBuffer buffer, VkMemoryRequirements *pMemoryRequirements);
VkResult yagl_host_vkCreateSemaphore(yagl_vk_object_name semaphore_name, const VkSemaphoreCreateInfo *pCreateInfo);
VkResult yagl_host_vkCreateEvent(yagl_vk_object_name event_name, const VkEventCreateInfo *pCreateInfo);
VkResult yagl_host_vkGetEventStatus(VkEvent event);
VkResult yagl_host_vkSetEvent(VkEvent event);
VkResult yagl_host_vkResetEvent(VkEvent event);
VkResult yagl_host_vkCreateQueryPool(yagl_vk_object_name query_pool_name, const VkQueryPoolCreateInfo *pCreateInfo);
VkResult yagl_host_vkGetQueryPoolResults(VkQueryPool queryPool, uint32_t firstQuery, uint32_t queryCount, size_t dataSize, void *pData, VkDeviceSize stride, VkQueryResultFlags flags);
VkResult yagl_host_vkCreateBuffer(yagl_vk_object_name buffer_name, const VkBufferCreateInfo *pCreateInfo);
VkResult yagl_host_vkBindBufferMemory(VkBuffer buffer, VkDeviceMemory memory, VkDeviceSize memoryOffset);
VkResult yagl_host_vkCreateBufferView(yagl_vk_object_name buffer_view_name, const VkBufferViewCreateInfo *pCreateInfo);
VkResult yagl_host_vkCreateImage(yagl_vk_object_name image_name, const VkImageCreateInfo *pCreateInfo);
VkResult yagl_host_vkBindImageMemory(VkImage image, VkDeviceMemory memory, VkDeviceSize deviceOffset);
void yagl_host_vkGetImageSubresourceLayout(VkImage image, const VkImageSubresource *pSubresource, VkSubresourceLayout *pLayout);
VkResult yagl_host_vkCreateImageView(yagl_vk_object_name image_view_name, const VkImageViewCreateInfo *pCreateInfo);
VkResult yagl_host_vkCreateShaderModule(yagl_vk_object_name shader_name, const VkShaderModuleCreateInfo *pCreateInfo);
VkResult yagl_host_vkCreatePipelineCache(yagl_vk_object_name pipeline_cache_name, const VkPipelineCacheCreateInfo *pCreateInfo);
VkResult yagl_host_vkGetPipelineCacheData(VkPipelineCache pipelineCache, size_t *pDataSize, void *pData);
VkResult yagl_host_vkMergePipelineCaches(VkPipelineCache dstCache, uint32_t srcCacheCount, const VkPipelineCache *pSrcCaches);
VkResult yagl_host_vkCreateGraphicsPipelines(VkPipelineCache  pipelineCache, uint32_t createInfoCount, const yagl_vk_object_name *pipeline_names, const VkGraphicsPipelineCreateInfo *pCreateInfos);
VkResult yagl_host_vkCreateComputePipelines(VkPipelineCache  pipelineCache, uint32_t createInfoCount, const yagl_vk_object_name *pipeline_names, const VkComputePipelineCreateInfo *pCreateInfos);
VkResult yagl_host_vkCreatePipelineLayout(yagl_vk_object_name pipeline_layout_name, const VkPipelineLayoutCreateInfo *pCreateInfo);
VkResult yagl_host_vkCreateSampler(yagl_vk_object_name sampler_name, const VkSamplerCreateInfo *pCreateInfo);
VkResult yagl_host_vkCreateDescriptorSetLayout(yagl_vk_object_name layout_name, const VkDescriptorSetLayoutCreateInfo *pCreateInfo);
VkResult yagl_host_vkCreateDescriptorPool(yagl_vk_object_name pool_name, const VkDescriptorPoolCreateInfo *pCreateInfo);
VkResult yagl_host_vkResetDescriptorPool(VkDescriptorPool descriptorPool, VkDescriptorPoolResetFlags flags);
VkResult yagl_host_vkAllocateDescriptorSets(const VkDescriptorSetAllocateInfo *pAllocateInfo, const yagl_vk_object_name *set_names);
void yagl_host_vkUpdateDescriptorSets(uint32_t descriptorWriteCount, const VkWriteDescriptorSet *pDescriptorWrites, uint32_t descriptorCopyCount, const VkCopyDescriptorSet *pDescriptorCopies);
VkResult yagl_host_vkCreateFramebuffer(yagl_vk_object_name framebuffer_name, const VkFramebufferCreateInfo *pCreateInfo);
VkResult yagl_host_vkCreateRenderPass(yagl_vk_object_name render_pass_name, const VkRenderPassCreateInfo *pCreateInfo);
void yagl_host_vkGetRenderAreaGranularity(VkRenderPass renderPass, VkExtent2D *pGranularity);
VkResult yagl_host_vkCreateCommandPool(yagl_vk_object_name pool_name, const VkCommandPoolCreateInfo *pCreateInfo);
VkResult yagl_host_vkResetCommandPool(VkCommandPool commandPool, VkCommandPoolResetFlags flags);
VkResult yagl_host_vkAllocateCommandBuffers(const VkCommandBufferAllocateInfo *pAllocateInfo, const yagl_vk_object_name *cmd_names);
VkResult yagl_host_vkBeginCommandBuffer(VkCommandBuffer commandBuffer, const VkCommandBufferBeginInfo *pBeginInfo);
VkResult yagl_host_vkEndCommandBuffer(VkCommandBuffer commandBuffer);
VkResult yagl_host_vkResetCommandBuffer(VkCommandBuffer commandBuffer, VkCommandBufferResetFlags flags);
void yagl_host_vkCmdBindPipeline(VkCommandBuffer commandBuffer, VkPipelineBindPoint pipelineBindPoint, VkPipeline pipeline);
void yagl_host_vkCmdSetViewport(VkCommandBuffer commandBuffer, uint32_t firstViewport, uint32_t viewportCount, const VkViewport *pViewports);
void yagl_host_vkCmdSetScissor(VkCommandBuffer commandBuffer, uint32_t firstScissor, uint32_t scissorCount, const VkRect2D *pScissors);
void yagl_host_vkCmdSetLineWidth(VkCommandBuffer commandBuffer, float lineWidth);
void yagl_host_vkCmdSetDepthBias(VkCommandBuffer commandBuffer, float depthBiasConstantFactor, float depthBiasClamp, float depthBiasSlopeFactor);
void yagl_host_vkCmdSetBlendConstants(VkCommandBuffer commandBuffer, const float blendConstants[4]);
void yagl_host_vkCmdSetDepthBounds(VkCommandBuffer commandBuffer, float minDepthBounds, float maxDepthBounds);
void yagl_host_vkCmdSetStencilCompareMask(VkCommandBuffer commandBuffer, VkStencilFaceFlags faceMask, uint32_t compareMask);
void yagl_host_vkCmdSetStencilWriteMask(VkCommandBuffer commandBuffer, VkStencilFaceFlags faceMask, uint32_t writeMask);
void yagl_host_vkCmdSetStencilReference(VkCommandBuffer commandBuffer, VkStencilFaceFlags faceMask, uint32_t reference);
void yagl_host_vkCmdBindDescriptorSets(VkCommandBuffer commandBuffer, VkPipelineBindPoint pipelineBindPoint, VkPipelineLayout layout, uint32_t firstSet, uint32_t descriptorSetCount, const VkDescriptorSet *pDescriptorSets, uint32_t dynamicOffsetCount, const uint32_t *pDynamicOffsets);
void yagl_host_vkCmdBindIndexBuffer(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, VkIndexType indexType);
void yagl_host_vkCmdBindVertexBuffers(VkCommandBuffer commandBuffer, uint32_t firstBinding, uint32_t bindingCount, const VkBuffer *pBuffers, const VkDeviceSize *pOffsets);
void yagl_host_vkCmdDraw(VkCommandBuffer commandBuffer, uint32_t vertexCount, uint32_t instanceCount, uint32_t firstVertex, uint32_t firstInstance);
void yagl_host_vkCmdDrawIndexed(VkCommandBuffer commandBuffer, uint32_t indexCount, uint32_t instanceCount, uint32_t firstIndex, int32_t vertexOffset, uint32_t firstInstance);
void yagl_host_vkCmdDrawIndirect(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, uint32_t drawCount, uint32_t stride);
void yagl_host_vkCmdDrawIndexedIndirect(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, uint32_t drawCount, uint32_t stride);
void yagl_host_vkCmdDispatch(VkCommandBuffer commandBuffer, uint32_t x, uint32_t y, uint32_t z);
void yagl_host_vkCmdDispatchIndirect(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset);
void yagl_host_vkCmdCopyBuffer(VkCommandBuffer commandBuffer, VkBuffer srcBuffer, VkBuffer dstBuffer, uint32_t regionCount, const VkBufferCopy *pRegions);
void yagl_host_vkCmdCopyImage(VkCommandBuffer commandBuffer, VkImage srcImage, VkImageLayout srcImageLayout, VkImage dstImage, VkImageLayout dstImageLayout, uint32_t regionCount, const VkImageCopy *pRegions);
void yagl_host_vkCmdBlitImage(VkCommandBuffer commandBuffer, VkImage srcImage, VkImageLayout srcImageLayout, VkImage dstImage, VkImageLayout dstImageLayout, uint32_t regionCount, const VkImageBlit *pRegions, VkFilter filter);
void yagl_host_vkCmdCopyBufferToImage(VkCommandBuffer commandBuffer, VkBuffer srcBuffer, VkImage dstImage, VkImageLayout dstImageLayout, uint32_t regionCount, const VkBufferImageCopy *pRegions);
void yagl_host_vkCmdCopyImageToBuffer(VkCommandBuffer commandBuffer, VkImage srcImage, VkImageLayout srcImageLayout, VkBuffer dstBuffer, uint32_t regionCount, const VkBufferImageCopy *pRegions);
void yagl_host_vkCmdUpdateBuffer(VkCommandBuffer commandBuffer, VkBuffer dstBuffer, VkDeviceSize dstOffset, VkDeviceSize dataSize, const void *pData);
void yagl_host_vkCmdFillBuffer(VkCommandBuffer commandBuffer, VkBuffer dstBuffer, VkDeviceSize dstOffset, VkDeviceSize size, uint32_t data);
void yagl_host_vkCmdClearColorImage(VkCommandBuffer commandBuffer, VkImage image, VkImageLayout imageLayout, const VkClearColorValue *pColor, uint32_t rangeCount, const VkImageSubresourceRange *pRanges);
void yagl_host_vkCmdClearDepthStencilImage(VkCommandBuffer commandBuffer, VkImage image, VkImageLayout imageLayout, const VkClearDepthStencilValue *pDepthStencil, uint32_t rangeCount, const VkImageSubresourceRange *pRanges);
void yagl_host_vkCmdClearAttachments(VkCommandBuffer commandBuffer, uint32_t attachmentCount, const VkClearAttachment *pAttachments, uint32_t rectCount, const VkClearRect *pRects);
void yagl_host_vkCmdResolveImage(VkCommandBuffer commandBuffer, VkImage srcImage, VkImageLayout srcImageLayout, VkImage dstImage, VkImageLayout dstImageLayout, uint32_t regionCount, const VkImageResolve *pRegions);
void yagl_host_vkCmdSetEvent(VkCommandBuffer commandBuffer, VkEvent event, VkPipelineStageFlags stageMask);
void yagl_host_vkCmdResetEvent(VkCommandBuffer commandBuffer, VkEvent event, VkPipelineStageFlags stageMask);
void yagl_host_vkCmdWaitEvents(VkCommandBuffer commandBuffer, uint32_t eventCount, const VkEvent *pEvents, VkPipelineStageFlags srcStageMask, VkPipelineStageFlags dstStageMask, uint32_t memoryBarrierCount, const VkMemoryBarrier *pMemoryBarriers, uint32_t bufferMemoryBarrierCount, const VkBufferMemoryBarrier *pBufferMemoryBarriers, uint32_t imageMemoryBarrierCount, const VkImageMemoryBarrier *pImageMemoryBarriers);
void yagl_host_vkCmdPipelineBarrier(VkCommandBuffer commandBuffer, VkPipelineStageFlags srcStageMask, VkPipelineStageFlags dstStageMask, VkDependencyFlags dependencyFlags, uint32_t memoryBarrierCount, const VkMemoryBarrier *pMemoryBarriers, uint32_t bufferMemoryBarrierCount, const VkBufferMemoryBarrier *pBufferMemoryBarriers, uint32_t imageMemoryBarrierCount, const VkImageMemoryBarrier *pImageMemoryBarriers);
void yagl_host_vkCmdBeginQuery(VkCommandBuffer commandBuffer, VkQueryPool queryPool, uint32_t query, VkQueryControlFlags flags);
void yagl_host_vkCmdEndQuery(VkCommandBuffer commandBuffer, VkQueryPool queryPool, uint32_t query);
void yagl_host_vkCmdResetQueryPool(VkCommandBuffer commandBuffer, VkQueryPool queryPool, uint32_t firstQuery, uint32_t queryCount);
void yagl_host_vkCmdWriteTimestamp(VkCommandBuffer commandBuffer, VkPipelineStageFlagBits pipelineStage, VkQueryPool queryPool, uint32_t query);
void yagl_host_vkCmdCopyQueryPoolResults(VkCommandBuffer commandBuffer, VkQueryPool queryPool, uint32_t firstQuery, uint32_t queryCount, VkBuffer dstBuffer, VkDeviceSize dstOffset, VkDeviceSize stride, VkQueryResultFlags flags);
void yagl_host_vkCmdPushConstants(VkCommandBuffer commandBuffer, VkPipelineLayout layout, VkShaderStageFlags stageFlags, uint32_t offset, uint32_t size, const void *pValues);
void yagl_host_vkCmdBeginRenderPass(VkCommandBuffer commandBuffer, const VkRenderPassBeginInfo *pRenderPassBegin, VkSubpassContents contents);
void yagl_host_vkCmdNextSubpass(VkCommandBuffer commandBuffer, VkSubpassContents contents);
void yagl_host_vkCmdEndRenderPass(VkCommandBuffer commandBuffer);
void yagl_host_vkCmdExecuteCommands(VkCommandBuffer commandBuffer, uint32_t commandBufferCount, const VkCommandBuffer *pCommandBuffers);
VkResult yagl_host_vkCreatePresentableImageYAGL(yagl_vk_object_name image_name, const VkImageCreateInfo *pCreateInfo, yagl_winsys_id surface_id);
VkResult yagl_host_vkAcquireNextImageYAGL(yagl_vk_object_name image_name, VkSemaphore semaphore, VkFence fence);
VkResult yagl_host_vkQueuePresentYAGL(uint32_t waitSemaphoreCount, const VkSemaphore *pWaitSemaphores, yagl_vk_object_name image_name);

#endif
