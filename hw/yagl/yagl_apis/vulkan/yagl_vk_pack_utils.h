#ifndef YAGL_VK_PACK_UTILS_H
#define YAGL_VK_PACK_UTILS_H

#include "yagl_vk_private.h"
#include "vulkan/vulkan.h"
#include "yagl_vk_packed_types.h"

static __inline void yagl_pack_VkAllocationCallbacks(packed_VkAllocationCallbacks *packed_arg, const VkAllocationCallbacks *arg)
{
    packed_arg->pUserData = (uint64_t)(uintptr_t)arg->pUserData;
    packed_arg->pfnAllocation = (uint64_t)(uintptr_t)arg->pfnAllocation;
    packed_arg->pfnReallocation = (uint64_t)(uintptr_t)arg->pfnReallocation;
    packed_arg->pfnFree = (uint64_t)(uintptr_t)arg->pfnFree;
    packed_arg->pfnInternalAllocation = (uint64_t)(uintptr_t)arg->pfnInternalAllocation;
    packed_arg->pfnInternalFree = (uint64_t)(uintptr_t)arg->pfnInternalFree;
}

static __inline void yagl_unpack_VkAllocationCallbacks(VkAllocationCallbacks *arg, const packed_VkAllocationCallbacks *packed_arg)
{
    arg->pUserData = (void *)(uintptr_t)packed_arg->pUserData;
    arg->pfnAllocation = (PFN_vkAllocationFunction)(uintptr_t)packed_arg->pfnAllocation;
    arg->pfnReallocation = (PFN_vkReallocationFunction)(uintptr_t)packed_arg->pfnReallocation;
    arg->pfnFree = (PFN_vkFreeFunction)(uintptr_t)packed_arg->pfnFree;
    arg->pfnInternalAllocation = (PFN_vkInternalAllocationNotification)(uintptr_t)packed_arg->pfnInternalAllocation;
    arg->pfnInternalFree = (PFN_vkInternalFreeNotification)(uintptr_t)packed_arg->pfnInternalFree;
}

static __inline void yagl_pack_VkAttachmentDescription(packed_VkAttachmentDescription *packed_arg, const VkAttachmentDescription *arg)
{
    packed_arg->flags = (VkAttachmentDescriptionFlags)arg->flags;
    packed_arg->format = (VkFormat)arg->format;
    packed_arg->samples = (VkSampleCountFlagBits)arg->samples;
    packed_arg->loadOp = (VkAttachmentLoadOp)arg->loadOp;
    packed_arg->storeOp = (VkAttachmentStoreOp)arg->storeOp;
    packed_arg->stencilLoadOp = (VkAttachmentLoadOp)arg->stencilLoadOp;
    packed_arg->stencilStoreOp = (VkAttachmentStoreOp)arg->stencilStoreOp;
    packed_arg->initialLayout = (VkImageLayout)arg->initialLayout;
    packed_arg->finalLayout = (VkImageLayout)arg->finalLayout;
}

static __inline void yagl_unpack_VkAttachmentDescription(VkAttachmentDescription *arg, const packed_VkAttachmentDescription *packed_arg)
{
    arg->flags = (VkAttachmentDescriptionFlags)packed_arg->flags;
    arg->format = (VkFormat)packed_arg->format;
    arg->samples = (VkSampleCountFlagBits)packed_arg->samples;
    arg->loadOp = (VkAttachmentLoadOp)packed_arg->loadOp;
    arg->storeOp = (VkAttachmentStoreOp)packed_arg->storeOp;
    arg->stencilLoadOp = (VkAttachmentLoadOp)packed_arg->stencilLoadOp;
    arg->stencilStoreOp = (VkAttachmentStoreOp)packed_arg->stencilStoreOp;
    arg->initialLayout = (VkImageLayout)packed_arg->initialLayout;
    arg->finalLayout = (VkImageLayout)packed_arg->finalLayout;
}

static __inline void yagl_pack_VkAttachmentReference(packed_VkAttachmentReference *packed_arg, const VkAttachmentReference *arg)
{
    packed_arg->attachment = (uint32_t)arg->attachment;
    packed_arg->layout = (VkImageLayout)arg->layout;
}

static __inline void yagl_unpack_VkAttachmentReference(VkAttachmentReference *arg, const packed_VkAttachmentReference *packed_arg)
{
    arg->attachment = (uint32_t)packed_arg->attachment;
    arg->layout = (VkImageLayout)packed_arg->layout;
}

static __inline void yagl_pack_VkBufferCopy(packed_VkBufferCopy *packed_arg, const VkBufferCopy *arg)
{
    packed_arg->srcOffset = (VkDeviceSize)arg->srcOffset;
    packed_arg->dstOffset = (VkDeviceSize)arg->dstOffset;
    packed_arg->size = (VkDeviceSize)arg->size;
}

static __inline void yagl_unpack_VkBufferCopy(VkBufferCopy *arg, const packed_VkBufferCopy *packed_arg)
{
    arg->srcOffset = (VkDeviceSize)packed_arg->srcOffset;
    arg->dstOffset = (VkDeviceSize)packed_arg->dstOffset;
    arg->size = (VkDeviceSize)packed_arg->size;
}

static __inline void yagl_pack_VkImageSubresourceLayers(packed_VkImageSubresourceLayers *packed_arg, const VkImageSubresourceLayers *arg)
{
    packed_arg->aspectMask = (VkImageAspectFlags)arg->aspectMask;
    packed_arg->mipLevel = (uint32_t)arg->mipLevel;
    packed_arg->baseArrayLayer = (uint32_t)arg->baseArrayLayer;
    packed_arg->layerCount = (uint32_t)arg->layerCount;
}

static __inline void yagl_unpack_VkImageSubresourceLayers(VkImageSubresourceLayers *arg, const packed_VkImageSubresourceLayers *packed_arg)
{
    arg->aspectMask = (VkImageAspectFlags)packed_arg->aspectMask;
    arg->mipLevel = (uint32_t)packed_arg->mipLevel;
    arg->baseArrayLayer = (uint32_t)packed_arg->baseArrayLayer;
    arg->layerCount = (uint32_t)packed_arg->layerCount;
}

static __inline void yagl_pack_VkOffset3D(packed_VkOffset3D *packed_arg, const VkOffset3D *arg)
{
    packed_arg->x = (int32_t)arg->x;
    packed_arg->y = (int32_t)arg->y;
    packed_arg->z = (int32_t)arg->z;
}

static __inline void yagl_unpack_VkOffset3D(VkOffset3D *arg, const packed_VkOffset3D *packed_arg)
{
    arg->x = (int32_t)packed_arg->x;
    arg->y = (int32_t)packed_arg->y;
    arg->z = (int32_t)packed_arg->z;
}

static __inline void yagl_pack_VkExtent3D(packed_VkExtent3D *packed_arg, const VkExtent3D *arg)
{
    packed_arg->width = (uint32_t)arg->width;
    packed_arg->height = (uint32_t)arg->height;
    packed_arg->depth = (uint32_t)arg->depth;
}

static __inline void yagl_unpack_VkExtent3D(VkExtent3D *arg, const packed_VkExtent3D *packed_arg)
{
    arg->width = (uint32_t)packed_arg->width;
    arg->height = (uint32_t)packed_arg->height;
    arg->depth = (uint32_t)packed_arg->depth;
}

static __inline void yagl_pack_VkBufferImageCopy(packed_VkBufferImageCopy *packed_arg, const VkBufferImageCopy *arg)
{
    packed_arg->bufferOffset = (VkDeviceSize)arg->bufferOffset;
    packed_arg->bufferRowLength = (uint32_t)arg->bufferRowLength;
    packed_arg->bufferImageHeight = (uint32_t)arg->bufferImageHeight;
    yagl_pack_VkImageSubresourceLayers(&packed_arg->imageSubresource, &arg->imageSubresource);
    yagl_pack_VkOffset3D(&packed_arg->imageOffset, &arg->imageOffset);
    yagl_pack_VkExtent3D(&packed_arg->imageExtent, &arg->imageExtent);
}

static __inline void yagl_unpack_VkBufferImageCopy(VkBufferImageCopy *arg, const packed_VkBufferImageCopy *packed_arg)
{
    arg->bufferOffset = (VkDeviceSize)packed_arg->bufferOffset;
    arg->bufferRowLength = (uint32_t)packed_arg->bufferRowLength;
    arg->bufferImageHeight = (uint32_t)packed_arg->bufferImageHeight;
    yagl_unpack_VkImageSubresourceLayers(&arg->imageSubresource, &packed_arg->imageSubresource);
    yagl_unpack_VkOffset3D(&arg->imageOffset, &packed_arg->imageOffset);
    yagl_unpack_VkExtent3D(&arg->imageExtent, &packed_arg->imageExtent);
}

static __inline void yagl_pack_VkBufferMemoryBarrier(packed_VkBufferMemoryBarrier *packed_arg, const VkBufferMemoryBarrier *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->srcAccessMask = (VkAccessFlags)arg->srcAccessMask;
    packed_arg->dstAccessMask = (VkAccessFlags)arg->dstAccessMask;
    packed_arg->srcQueueFamilyIndex = (uint32_t)arg->srcQueueFamilyIndex;
    packed_arg->dstQueueFamilyIndex = (uint32_t)arg->dstQueueFamilyIndex;
    packed_arg->buffer = YAGL_VK_GET_GLOBAL_NAME(VkBuffer, arg->buffer);
    packed_arg->offset = (VkDeviceSize)arg->offset;
    packed_arg->size = (VkDeviceSize)arg->size;
}

static __inline void yagl_unpack_VkBufferMemoryBarrier(VkBufferMemoryBarrier *arg, const packed_VkBufferMemoryBarrier *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->srcAccessMask = (VkAccessFlags)packed_arg->srcAccessMask;
    arg->dstAccessMask = (VkAccessFlags)packed_arg->dstAccessMask;
    arg->srcQueueFamilyIndex = (uint32_t)packed_arg->srcQueueFamilyIndex;
    arg->dstQueueFamilyIndex = (uint32_t)packed_arg->dstQueueFamilyIndex;
    arg->buffer = YAGL_VK_GET_HANDLE_NODISP(VkBuffer, packed_arg->buffer);
    arg->offset = (VkDeviceSize)packed_arg->offset;
    arg->size = (VkDeviceSize)packed_arg->size;
}

static __inline void yagl_pack_VkBufferViewCreateInfo(packed_VkBufferViewCreateInfo *packed_arg, const VkBufferViewCreateInfo *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->flags = (VkBufferViewCreateFlags)arg->flags;
    packed_arg->buffer = YAGL_VK_GET_GLOBAL_NAME(VkBuffer, arg->buffer);
    packed_arg->format = (VkFormat)arg->format;
    packed_arg->offset = (VkDeviceSize)arg->offset;
    packed_arg->range = (VkDeviceSize)arg->range;
}

static __inline void yagl_unpack_VkBufferViewCreateInfo(VkBufferViewCreateInfo *arg, const packed_VkBufferViewCreateInfo *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->flags = (VkBufferViewCreateFlags)packed_arg->flags;
    arg->buffer = YAGL_VK_GET_HANDLE_NODISP(VkBuffer, packed_arg->buffer);
    arg->format = (VkFormat)packed_arg->format;
    arg->offset = (VkDeviceSize)packed_arg->offset;
    arg->range = (VkDeviceSize)packed_arg->range;
}

static __inline void yagl_pack_VkClearColorValue(packed_VkClearColorValue *packed_arg, const VkClearColorValue *arg)
{
    memcpy(&packed_arg->float32[0], &arg->float32[0], sizeof(float) * 4);
    memcpy(&packed_arg->int32[0], &arg->int32[0], sizeof(int32_t) * 4);
    memcpy(&packed_arg->uint32[0], &arg->uint32[0], sizeof(uint32_t) * 4);
}

static __inline void yagl_unpack_VkClearColorValue(VkClearColorValue *arg, const packed_VkClearColorValue *packed_arg)
{
    memcpy(&arg->float32[0], &packed_arg->float32[0], sizeof(float) * 4);
    memcpy(&arg->int32[0], &packed_arg->int32[0], sizeof(int32_t) * 4);
    memcpy(&arg->uint32[0], &packed_arg->uint32[0], sizeof(uint32_t) * 4);
}

static __inline void yagl_pack_VkClearDepthStencilValue(packed_VkClearDepthStencilValue *packed_arg, const VkClearDepthStencilValue *arg)
{
    packed_arg->depth = (float)arg->depth;
    packed_arg->stencil = (uint32_t)arg->stencil;
}

static __inline void yagl_unpack_VkClearDepthStencilValue(VkClearDepthStencilValue *arg, const packed_VkClearDepthStencilValue *packed_arg)
{
    arg->depth = (float)packed_arg->depth;
    arg->stencil = (uint32_t)packed_arg->stencil;
}

static __inline void yagl_pack_VkClearValue(packed_VkClearValue *packed_arg, const VkClearValue *arg)
{
    yagl_pack_VkClearColorValue(&packed_arg->color, &arg->color);
    yagl_pack_VkClearDepthStencilValue(&packed_arg->depthStencil, &arg->depthStencil);
}

static __inline void yagl_unpack_VkClearValue(VkClearValue *arg, const packed_VkClearValue *packed_arg)
{
    yagl_unpack_VkClearColorValue(&arg->color, &packed_arg->color);
    yagl_unpack_VkClearDepthStencilValue(&arg->depthStencil, &packed_arg->depthStencil);
}

static __inline void yagl_pack_VkClearAttachment(packed_VkClearAttachment *packed_arg, const VkClearAttachment *arg)
{
    packed_arg->aspectMask = (VkImageAspectFlags)arg->aspectMask;
    packed_arg->colorAttachment = (uint32_t)arg->colorAttachment;
    yagl_pack_VkClearValue(&packed_arg->clearValue, &arg->clearValue);
}

static __inline void yagl_unpack_VkClearAttachment(VkClearAttachment *arg, const packed_VkClearAttachment *packed_arg)
{
    arg->aspectMask = (VkImageAspectFlags)packed_arg->aspectMask;
    arg->colorAttachment = (uint32_t)packed_arg->colorAttachment;
    yagl_unpack_VkClearValue(&arg->clearValue, &packed_arg->clearValue);
}

static __inline void yagl_pack_VkOffset2D(packed_VkOffset2D *packed_arg, const VkOffset2D *arg)
{
    packed_arg->x = (int32_t)arg->x;
    packed_arg->y = (int32_t)arg->y;
}

static __inline void yagl_unpack_VkOffset2D(VkOffset2D *arg, const packed_VkOffset2D *packed_arg)
{
    arg->x = (int32_t)packed_arg->x;
    arg->y = (int32_t)packed_arg->y;
}

static __inline void yagl_pack_VkExtent2D(packed_VkExtent2D *packed_arg, const VkExtent2D *arg)
{
    packed_arg->width = (uint32_t)arg->width;
    packed_arg->height = (uint32_t)arg->height;
}

static __inline void yagl_unpack_VkExtent2D(VkExtent2D *arg, const packed_VkExtent2D *packed_arg)
{
    arg->width = (uint32_t)packed_arg->width;
    arg->height = (uint32_t)packed_arg->height;
}

static __inline void yagl_pack_VkRect2D(packed_VkRect2D *packed_arg, const VkRect2D *arg)
{
    yagl_pack_VkOffset2D(&packed_arg->offset, &arg->offset);
    yagl_pack_VkExtent2D(&packed_arg->extent, &arg->extent);
}

static __inline void yagl_unpack_VkRect2D(VkRect2D *arg, const packed_VkRect2D *packed_arg)
{
    yagl_unpack_VkOffset2D(&arg->offset, &packed_arg->offset);
    yagl_unpack_VkExtent2D(&arg->extent, &packed_arg->extent);
}

static __inline void yagl_pack_VkClearRect(packed_VkClearRect *packed_arg, const VkClearRect *arg)
{
    yagl_pack_VkRect2D(&packed_arg->rect, &arg->rect);
    packed_arg->baseArrayLayer = (uint32_t)arg->baseArrayLayer;
    packed_arg->layerCount = (uint32_t)arg->layerCount;
}

static __inline void yagl_unpack_VkClearRect(VkClearRect *arg, const packed_VkClearRect *packed_arg)
{
    yagl_unpack_VkRect2D(&arg->rect, &packed_arg->rect);
    arg->baseArrayLayer = (uint32_t)packed_arg->baseArrayLayer;
    arg->layerCount = (uint32_t)packed_arg->layerCount;
}

static __inline void yagl_pack_VkCommandBufferAllocateInfo(packed_VkCommandBufferAllocateInfo *packed_arg, const VkCommandBufferAllocateInfo *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->commandPool = YAGL_VK_GET_GLOBAL_NAME(VkCommandPool, arg->commandPool);
    packed_arg->level = (VkCommandBufferLevel)arg->level;
    packed_arg->commandBufferCount = (uint32_t)arg->commandBufferCount;
}

static __inline void yagl_unpack_VkCommandBufferAllocateInfo(VkCommandBufferAllocateInfo *arg, const packed_VkCommandBufferAllocateInfo *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->commandPool = YAGL_VK_GET_HANDLE_NODISP(VkCommandPool, packed_arg->commandPool);
    arg->level = (VkCommandBufferLevel)packed_arg->level;
    arg->commandBufferCount = (uint32_t)packed_arg->commandBufferCount;
}

static __inline void yagl_pack_VkCommandBufferInheritanceInfo(packed_VkCommandBufferInheritanceInfo *packed_arg, const VkCommandBufferInheritanceInfo *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->renderPass = YAGL_VK_GET_GLOBAL_NAME(VkRenderPass, arg->renderPass);
    packed_arg->subpass = (uint32_t)arg->subpass;
    packed_arg->framebuffer = YAGL_VK_GET_GLOBAL_NAME(VkFramebuffer, arg->framebuffer);
    packed_arg->occlusionQueryEnable = (VkBool32)arg->occlusionQueryEnable;
    packed_arg->queryFlags = (VkQueryControlFlags)arg->queryFlags;
    packed_arg->pipelineStatistics = (VkQueryPipelineStatisticFlags)arg->pipelineStatistics;
}

static __inline void yagl_unpack_VkCommandBufferInheritanceInfo(VkCommandBufferInheritanceInfo *arg, const packed_VkCommandBufferInheritanceInfo *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->renderPass = YAGL_VK_GET_HANDLE_NODISP(VkRenderPass, packed_arg->renderPass);
    arg->subpass = (uint32_t)packed_arg->subpass;
    arg->framebuffer = YAGL_VK_GET_HANDLE_NODISP(VkFramebuffer, packed_arg->framebuffer);
    arg->occlusionQueryEnable = (VkBool32)packed_arg->occlusionQueryEnable;
    arg->queryFlags = (VkQueryControlFlags)packed_arg->queryFlags;
    arg->pipelineStatistics = (VkQueryPipelineStatisticFlags)packed_arg->pipelineStatistics;
}

static __inline void yagl_pack_VkCommandPoolCreateInfo(packed_VkCommandPoolCreateInfo *packed_arg, const VkCommandPoolCreateInfo *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->flags = (VkCommandPoolCreateFlags)arg->flags;
    packed_arg->queueFamilyIndex = (uint32_t)arg->queueFamilyIndex;
}

static __inline void yagl_unpack_VkCommandPoolCreateInfo(VkCommandPoolCreateInfo *arg, const packed_VkCommandPoolCreateInfo *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->flags = (VkCommandPoolCreateFlags)packed_arg->flags;
    arg->queueFamilyIndex = (uint32_t)packed_arg->queueFamilyIndex;
}

static __inline void yagl_pack_VkComponentMapping(packed_VkComponentMapping *packed_arg, const VkComponentMapping *arg)
{
    packed_arg->r = (VkComponentSwizzle)arg->r;
    packed_arg->g = (VkComponentSwizzle)arg->g;
    packed_arg->b = (VkComponentSwizzle)arg->b;
    packed_arg->a = (VkComponentSwizzle)arg->a;
}

static __inline void yagl_unpack_VkComponentMapping(VkComponentMapping *arg, const packed_VkComponentMapping *packed_arg)
{
    arg->r = (VkComponentSwizzle)packed_arg->r;
    arg->g = (VkComponentSwizzle)packed_arg->g;
    arg->b = (VkComponentSwizzle)packed_arg->b;
    arg->a = (VkComponentSwizzle)packed_arg->a;
}

static __inline void yagl_pack_VkCopyDescriptorSet(packed_VkCopyDescriptorSet *packed_arg, const VkCopyDescriptorSet *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->srcSet = YAGL_VK_GET_GLOBAL_NAME(VkDescriptorSet, arg->srcSet);
    packed_arg->srcBinding = (uint32_t)arg->srcBinding;
    packed_arg->srcArrayElement = (uint32_t)arg->srcArrayElement;
    packed_arg->dstSet = YAGL_VK_GET_GLOBAL_NAME(VkDescriptorSet, arg->dstSet);
    packed_arg->dstBinding = (uint32_t)arg->dstBinding;
    packed_arg->dstArrayElement = (uint32_t)arg->dstArrayElement;
    packed_arg->descriptorCount = (uint32_t)arg->descriptorCount;
}

static __inline void yagl_unpack_VkCopyDescriptorSet(VkCopyDescriptorSet *arg, const packed_VkCopyDescriptorSet *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->srcSet = YAGL_VK_GET_HANDLE_NODISP(VkDescriptorSet, packed_arg->srcSet);
    arg->srcBinding = (uint32_t)packed_arg->srcBinding;
    arg->srcArrayElement = (uint32_t)packed_arg->srcArrayElement;
    arg->dstSet = YAGL_VK_GET_HANDLE_NODISP(VkDescriptorSet, packed_arg->dstSet);
    arg->dstBinding = (uint32_t)packed_arg->dstBinding;
    arg->dstArrayElement = (uint32_t)packed_arg->dstArrayElement;
    arg->descriptorCount = (uint32_t)packed_arg->descriptorCount;
}

static __inline void yagl_pack_VkDebugReportCallbackCreateInfoEXT(packed_VkDebugReportCallbackCreateInfoEXT *packed_arg, const VkDebugReportCallbackCreateInfoEXT *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->flags = (VkDebugReportFlagsEXT)arg->flags;
    packed_arg->pfnCallback = (uint64_t)(uintptr_t)arg->pfnCallback;
    packed_arg->pUserData = (uint64_t)(uintptr_t)arg->pUserData;
}

static __inline void yagl_unpack_VkDebugReportCallbackCreateInfoEXT(VkDebugReportCallbackCreateInfoEXT *arg, const packed_VkDebugReportCallbackCreateInfoEXT *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->flags = (VkDebugReportFlagsEXT)packed_arg->flags;
    arg->pfnCallback = (PFN_vkDebugReportCallbackEXT)(uintptr_t)packed_arg->pfnCallback;
    arg->pUserData = (void *)(uintptr_t)packed_arg->pUserData;
}

static __inline void yagl_pack_VkDedicatedAllocationBufferCreateInfoNV(packed_VkDedicatedAllocationBufferCreateInfoNV *packed_arg, const VkDedicatedAllocationBufferCreateInfoNV *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->dedicatedAllocation = (VkBool32)arg->dedicatedAllocation;
}

static __inline void yagl_unpack_VkDedicatedAllocationBufferCreateInfoNV(VkDedicatedAllocationBufferCreateInfoNV *arg, const packed_VkDedicatedAllocationBufferCreateInfoNV *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->dedicatedAllocation = (VkBool32)packed_arg->dedicatedAllocation;
}

static __inline void yagl_pack_VkDedicatedAllocationImageCreateInfoNV(packed_VkDedicatedAllocationImageCreateInfoNV *packed_arg, const VkDedicatedAllocationImageCreateInfoNV *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->dedicatedAllocation = (VkBool32)arg->dedicatedAllocation;
}

static __inline void yagl_unpack_VkDedicatedAllocationImageCreateInfoNV(VkDedicatedAllocationImageCreateInfoNV *arg, const packed_VkDedicatedAllocationImageCreateInfoNV *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->dedicatedAllocation = (VkBool32)packed_arg->dedicatedAllocation;
}

static __inline void yagl_pack_VkDedicatedAllocationMemoryAllocateInfoNV(packed_VkDedicatedAllocationMemoryAllocateInfoNV *packed_arg, const VkDedicatedAllocationMemoryAllocateInfoNV *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->image = YAGL_VK_GET_GLOBAL_NAME(VkImage, arg->image);
    packed_arg->buffer = YAGL_VK_GET_GLOBAL_NAME(VkBuffer, arg->buffer);
}

static __inline void yagl_unpack_VkDedicatedAllocationMemoryAllocateInfoNV(VkDedicatedAllocationMemoryAllocateInfoNV *arg, const packed_VkDedicatedAllocationMemoryAllocateInfoNV *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->image = YAGL_VK_GET_HANDLE_NODISP(VkImage, packed_arg->image);
    arg->buffer = YAGL_VK_GET_HANDLE_NODISP(VkBuffer, packed_arg->buffer);
}

static __inline void yagl_pack_VkDescriptorBufferInfo(packed_VkDescriptorBufferInfo *packed_arg, const VkDescriptorBufferInfo *arg)
{
    packed_arg->buffer = YAGL_VK_GET_GLOBAL_NAME(VkBuffer, arg->buffer);
    packed_arg->offset = (VkDeviceSize)arg->offset;
    packed_arg->range = (VkDeviceSize)arg->range;
}

static __inline void yagl_unpack_VkDescriptorBufferInfo(VkDescriptorBufferInfo *arg, const packed_VkDescriptorBufferInfo *packed_arg)
{
    arg->buffer = YAGL_VK_GET_HANDLE_NODISP(VkBuffer, packed_arg->buffer);
    arg->offset = (VkDeviceSize)packed_arg->offset;
    arg->range = (VkDeviceSize)packed_arg->range;
}

static __inline void yagl_pack_VkDescriptorImageInfo(packed_VkDescriptorImageInfo *packed_arg, const VkDescriptorImageInfo *arg)
{
    packed_arg->sampler = YAGL_VK_GET_GLOBAL_NAME(VkSampler, arg->sampler);
    packed_arg->imageView = YAGL_VK_GET_GLOBAL_NAME(VkImageView, arg->imageView);
    packed_arg->imageLayout = (VkImageLayout)arg->imageLayout;
}

static __inline void yagl_unpack_VkDescriptorImageInfo(VkDescriptorImageInfo *arg, const packed_VkDescriptorImageInfo *packed_arg)
{
    arg->sampler = YAGL_VK_GET_HANDLE_NODISP(VkSampler, packed_arg->sampler);
    arg->imageView = YAGL_VK_GET_HANDLE_NODISP(VkImageView, packed_arg->imageView);
    arg->imageLayout = (VkImageLayout)packed_arg->imageLayout;
}

static __inline void yagl_pack_VkDescriptorPoolSize(packed_VkDescriptorPoolSize *packed_arg, const VkDescriptorPoolSize *arg)
{
    packed_arg->type = (VkDescriptorType)arg->type;
    packed_arg->descriptorCount = (uint32_t)arg->descriptorCount;
}

static __inline void yagl_unpack_VkDescriptorPoolSize(VkDescriptorPoolSize *arg, const packed_VkDescriptorPoolSize *packed_arg)
{
    arg->type = (VkDescriptorType)packed_arg->type;
    arg->descriptorCount = (uint32_t)packed_arg->descriptorCount;
}

static __inline void yagl_pack_VkDispatchIndirectCommand(packed_VkDispatchIndirectCommand *packed_arg, const VkDispatchIndirectCommand *arg)
{
    packed_arg->x = (uint32_t)arg->x;
    packed_arg->y = (uint32_t)arg->y;
    packed_arg->z = (uint32_t)arg->z;
}

static __inline void yagl_unpack_VkDispatchIndirectCommand(VkDispatchIndirectCommand *arg, const packed_VkDispatchIndirectCommand *packed_arg)
{
    arg->x = (uint32_t)packed_arg->x;
    arg->y = (uint32_t)packed_arg->y;
    arg->z = (uint32_t)packed_arg->z;
}

static __inline void yagl_pack_VkDisplayModeParametersKHR(packed_VkDisplayModeParametersKHR *packed_arg, const VkDisplayModeParametersKHR *arg)
{
    yagl_pack_VkExtent2D(&packed_arg->visibleRegion, &arg->visibleRegion);
    packed_arg->refreshRate = (uint32_t)arg->refreshRate;
}

static __inline void yagl_unpack_VkDisplayModeParametersKHR(VkDisplayModeParametersKHR *arg, const packed_VkDisplayModeParametersKHR *packed_arg)
{
    yagl_unpack_VkExtent2D(&arg->visibleRegion, &packed_arg->visibleRegion);
    arg->refreshRate = (uint32_t)packed_arg->refreshRate;
}

static __inline void yagl_pack_VkDisplayModeCreateInfoKHR(packed_VkDisplayModeCreateInfoKHR *packed_arg, const VkDisplayModeCreateInfoKHR *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->flags = (VkDisplayModeCreateFlagsKHR)arg->flags;
    yagl_pack_VkDisplayModeParametersKHR(&packed_arg->parameters, &arg->parameters);
}

static __inline void yagl_unpack_VkDisplayModeCreateInfoKHR(VkDisplayModeCreateInfoKHR *arg, const packed_VkDisplayModeCreateInfoKHR *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->flags = (VkDisplayModeCreateFlagsKHR)packed_arg->flags;
    yagl_unpack_VkDisplayModeParametersKHR(&arg->parameters, &packed_arg->parameters);
}

static __inline void yagl_pack_VkDisplayPlaneCapabilitiesKHR(packed_VkDisplayPlaneCapabilitiesKHR *packed_arg, const VkDisplayPlaneCapabilitiesKHR *arg)
{
    packed_arg->supportedAlpha = (VkDisplayPlaneAlphaFlagsKHR)arg->supportedAlpha;
    yagl_pack_VkOffset2D(&packed_arg->minSrcPosition, &arg->minSrcPosition);
    yagl_pack_VkOffset2D(&packed_arg->maxSrcPosition, &arg->maxSrcPosition);
    yagl_pack_VkExtent2D(&packed_arg->minSrcExtent, &arg->minSrcExtent);
    yagl_pack_VkExtent2D(&packed_arg->maxSrcExtent, &arg->maxSrcExtent);
    yagl_pack_VkOffset2D(&packed_arg->minDstPosition, &arg->minDstPosition);
    yagl_pack_VkOffset2D(&packed_arg->maxDstPosition, &arg->maxDstPosition);
    yagl_pack_VkExtent2D(&packed_arg->minDstExtent, &arg->minDstExtent);
    yagl_pack_VkExtent2D(&packed_arg->maxDstExtent, &arg->maxDstExtent);
}

static __inline void yagl_unpack_VkDisplayPlaneCapabilitiesKHR(VkDisplayPlaneCapabilitiesKHR *arg, const packed_VkDisplayPlaneCapabilitiesKHR *packed_arg)
{
    arg->supportedAlpha = (VkDisplayPlaneAlphaFlagsKHR)packed_arg->supportedAlpha;
    yagl_unpack_VkOffset2D(&arg->minSrcPosition, &packed_arg->minSrcPosition);
    yagl_unpack_VkOffset2D(&arg->maxSrcPosition, &packed_arg->maxSrcPosition);
    yagl_unpack_VkExtent2D(&arg->minSrcExtent, &packed_arg->minSrcExtent);
    yagl_unpack_VkExtent2D(&arg->maxSrcExtent, &packed_arg->maxSrcExtent);
    yagl_unpack_VkOffset2D(&arg->minDstPosition, &packed_arg->minDstPosition);
    yagl_unpack_VkOffset2D(&arg->maxDstPosition, &packed_arg->maxDstPosition);
    yagl_unpack_VkExtent2D(&arg->minDstExtent, &packed_arg->minDstExtent);
    yagl_unpack_VkExtent2D(&arg->maxDstExtent, &packed_arg->maxDstExtent);
}

static __inline void yagl_pack_VkDisplayPresentInfoKHR(packed_VkDisplayPresentInfoKHR *packed_arg, const VkDisplayPresentInfoKHR *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    yagl_pack_VkRect2D(&packed_arg->srcRect, &arg->srcRect);
    yagl_pack_VkRect2D(&packed_arg->dstRect, &arg->dstRect);
    packed_arg->persistent = (VkBool32)arg->persistent;
}

static __inline void yagl_unpack_VkDisplayPresentInfoKHR(VkDisplayPresentInfoKHR *arg, const packed_VkDisplayPresentInfoKHR *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    yagl_unpack_VkRect2D(&arg->srcRect, &packed_arg->srcRect);
    yagl_unpack_VkRect2D(&arg->dstRect, &packed_arg->dstRect);
    arg->persistent = (VkBool32)packed_arg->persistent;
}

static __inline void yagl_pack_VkDrawIndexedIndirectCommand(packed_VkDrawIndexedIndirectCommand *packed_arg, const VkDrawIndexedIndirectCommand *arg)
{
    packed_arg->indexCount = (uint32_t)arg->indexCount;
    packed_arg->instanceCount = (uint32_t)arg->instanceCount;
    packed_arg->firstIndex = (uint32_t)arg->firstIndex;
    packed_arg->vertexOffset = (int32_t)arg->vertexOffset;
    packed_arg->firstInstance = (uint32_t)arg->firstInstance;
}

static __inline void yagl_unpack_VkDrawIndexedIndirectCommand(VkDrawIndexedIndirectCommand *arg, const packed_VkDrawIndexedIndirectCommand *packed_arg)
{
    arg->indexCount = (uint32_t)packed_arg->indexCount;
    arg->instanceCount = (uint32_t)packed_arg->instanceCount;
    arg->firstIndex = (uint32_t)packed_arg->firstIndex;
    arg->vertexOffset = (int32_t)packed_arg->vertexOffset;
    arg->firstInstance = (uint32_t)packed_arg->firstInstance;
}

static __inline void yagl_pack_VkDrawIndirectCommand(packed_VkDrawIndirectCommand *packed_arg, const VkDrawIndirectCommand *arg)
{
    packed_arg->vertexCount = (uint32_t)arg->vertexCount;
    packed_arg->instanceCount = (uint32_t)arg->instanceCount;
    packed_arg->firstVertex = (uint32_t)arg->firstVertex;
    packed_arg->firstInstance = (uint32_t)arg->firstInstance;
}

static __inline void yagl_unpack_VkDrawIndirectCommand(VkDrawIndirectCommand *arg, const packed_VkDrawIndirectCommand *packed_arg)
{
    arg->vertexCount = (uint32_t)packed_arg->vertexCount;
    arg->instanceCount = (uint32_t)packed_arg->instanceCount;
    arg->firstVertex = (uint32_t)packed_arg->firstVertex;
    arg->firstInstance = (uint32_t)packed_arg->firstInstance;
}

static __inline void yagl_pack_VkEventCreateInfo(packed_VkEventCreateInfo *packed_arg, const VkEventCreateInfo *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->flags = (VkEventCreateFlags)arg->flags;
}

static __inline void yagl_unpack_VkEventCreateInfo(VkEventCreateInfo *arg, const packed_VkEventCreateInfo *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->flags = (VkEventCreateFlags)packed_arg->flags;
}

static __inline void yagl_pack_VkExportMemoryAllocateInfoNV(packed_VkExportMemoryAllocateInfoNV *packed_arg, const VkExportMemoryAllocateInfoNV *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->handleTypes = (VkExternalMemoryHandleTypeFlagsNV)arg->handleTypes;
}

static __inline void yagl_unpack_VkExportMemoryAllocateInfoNV(VkExportMemoryAllocateInfoNV *arg, const packed_VkExportMemoryAllocateInfoNV *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->handleTypes = (VkExternalMemoryHandleTypeFlagsNV)packed_arg->handleTypes;
}

static __inline void yagl_pack_VkExtensionProperties(packed_VkExtensionProperties *packed_arg, const VkExtensionProperties *arg)
{
    memcpy(&packed_arg->extensionName[0], &arg->extensionName[0], sizeof(char) * VK_MAX_EXTENSION_NAME_SIZE);
    packed_arg->specVersion = (uint32_t)arg->specVersion;
}

static __inline void yagl_unpack_VkExtensionProperties(VkExtensionProperties *arg, const packed_VkExtensionProperties *packed_arg)
{
    memcpy(&arg->extensionName[0], &packed_arg->extensionName[0], sizeof(char) * VK_MAX_EXTENSION_NAME_SIZE);
    arg->specVersion = (uint32_t)packed_arg->specVersion;
}

static __inline void yagl_pack_VkImageFormatProperties(packed_VkImageFormatProperties *packed_arg, const VkImageFormatProperties *arg)
{
    yagl_pack_VkExtent3D(&packed_arg->maxExtent, &arg->maxExtent);
    packed_arg->maxMipLevels = (uint32_t)arg->maxMipLevels;
    packed_arg->maxArrayLayers = (uint32_t)arg->maxArrayLayers;
    packed_arg->sampleCounts = (VkSampleCountFlags)arg->sampleCounts;
    packed_arg->maxResourceSize = (VkDeviceSize)arg->maxResourceSize;
}

static __inline void yagl_unpack_VkImageFormatProperties(VkImageFormatProperties *arg, const packed_VkImageFormatProperties *packed_arg)
{
    yagl_unpack_VkExtent3D(&arg->maxExtent, &packed_arg->maxExtent);
    arg->maxMipLevels = (uint32_t)packed_arg->maxMipLevels;
    arg->maxArrayLayers = (uint32_t)packed_arg->maxArrayLayers;
    arg->sampleCounts = (VkSampleCountFlags)packed_arg->sampleCounts;
    arg->maxResourceSize = (VkDeviceSize)packed_arg->maxResourceSize;
}

static __inline void yagl_pack_VkExternalImageFormatPropertiesNV(packed_VkExternalImageFormatPropertiesNV *packed_arg, const VkExternalImageFormatPropertiesNV *arg)
{
    yagl_pack_VkImageFormatProperties(&packed_arg->imageFormatProperties, &arg->imageFormatProperties);
    packed_arg->externalMemoryFeatures = (VkExternalMemoryFeatureFlagsNV)arg->externalMemoryFeatures;
    packed_arg->exportFromImportedHandleTypes = (VkExternalMemoryHandleTypeFlagsNV)arg->exportFromImportedHandleTypes;
    packed_arg->compatibleHandleTypes = (VkExternalMemoryHandleTypeFlagsNV)arg->compatibleHandleTypes;
}

static __inline void yagl_unpack_VkExternalImageFormatPropertiesNV(VkExternalImageFormatPropertiesNV *arg, const packed_VkExternalImageFormatPropertiesNV *packed_arg)
{
    yagl_unpack_VkImageFormatProperties(&arg->imageFormatProperties, &packed_arg->imageFormatProperties);
    arg->externalMemoryFeatures = (VkExternalMemoryFeatureFlagsNV)packed_arg->externalMemoryFeatures;
    arg->exportFromImportedHandleTypes = (VkExternalMemoryHandleTypeFlagsNV)packed_arg->exportFromImportedHandleTypes;
    arg->compatibleHandleTypes = (VkExternalMemoryHandleTypeFlagsNV)packed_arg->compatibleHandleTypes;
}

static __inline void yagl_pack_VkExternalMemoryImageCreateInfoNV(packed_VkExternalMemoryImageCreateInfoNV *packed_arg, const VkExternalMemoryImageCreateInfoNV *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->handleTypes = (VkExternalMemoryHandleTypeFlagsNV)arg->handleTypes;
}

static __inline void yagl_unpack_VkExternalMemoryImageCreateInfoNV(VkExternalMemoryImageCreateInfoNV *arg, const packed_VkExternalMemoryImageCreateInfoNV *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->handleTypes = (VkExternalMemoryHandleTypeFlagsNV)packed_arg->handleTypes;
}

static __inline void yagl_pack_VkFenceCreateInfo(packed_VkFenceCreateInfo *packed_arg, const VkFenceCreateInfo *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->flags = (VkFenceCreateFlags)arg->flags;
}

static __inline void yagl_unpack_VkFenceCreateInfo(VkFenceCreateInfo *arg, const packed_VkFenceCreateInfo *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->flags = (VkFenceCreateFlags)packed_arg->flags;
}

static __inline void yagl_pack_VkFormatProperties(packed_VkFormatProperties *packed_arg, const VkFormatProperties *arg)
{
    packed_arg->linearTilingFeatures = (VkFormatFeatureFlags)arg->linearTilingFeatures;
    packed_arg->optimalTilingFeatures = (VkFormatFeatureFlags)arg->optimalTilingFeatures;
    packed_arg->bufferFeatures = (VkFormatFeatureFlags)arg->bufferFeatures;
}

static __inline void yagl_unpack_VkFormatProperties(VkFormatProperties *arg, const packed_VkFormatProperties *packed_arg)
{
    arg->linearTilingFeatures = (VkFormatFeatureFlags)packed_arg->linearTilingFeatures;
    arg->optimalTilingFeatures = (VkFormatFeatureFlags)packed_arg->optimalTilingFeatures;
    arg->bufferFeatures = (VkFormatFeatureFlags)packed_arg->bufferFeatures;
}

static __inline void yagl_pack_VkImageBlit(packed_VkImageBlit *packed_arg, const VkImageBlit *arg)
{
    size_t i0 = 0;
    yagl_pack_VkImageSubresourceLayers(&packed_arg->srcSubresource, &arg->srcSubresource);

    for (i0 = 0; i0 < 2; ++i0) {
        yagl_pack_VkOffset3D(&packed_arg->srcOffsets[i0], &arg->srcOffsets[i0]);
    }
    yagl_pack_VkImageSubresourceLayers(&packed_arg->dstSubresource, &arg->dstSubresource);

    for (i0 = 0; i0 < 2; ++i0) {
        yagl_pack_VkOffset3D(&packed_arg->dstOffsets[i0], &arg->dstOffsets[i0]);
    }
}

static __inline void yagl_unpack_VkImageBlit(VkImageBlit *arg, const packed_VkImageBlit *packed_arg)
{
    size_t i0 = 0;
    yagl_unpack_VkImageSubresourceLayers(&arg->srcSubresource, &packed_arg->srcSubresource);

    for (i0 = 0; i0 < 2; ++i0) {
        yagl_unpack_VkOffset3D(&arg->srcOffsets[i0], &packed_arg->srcOffsets[i0]);
    }
    yagl_unpack_VkImageSubresourceLayers(&arg->dstSubresource, &packed_arg->dstSubresource);

    for (i0 = 0; i0 < 2; ++i0) {
        yagl_unpack_VkOffset3D(&arg->dstOffsets[i0], &packed_arg->dstOffsets[i0]);
    }
}

static __inline void yagl_pack_VkImageCopy(packed_VkImageCopy *packed_arg, const VkImageCopy *arg)
{
    yagl_pack_VkImageSubresourceLayers(&packed_arg->srcSubresource, &arg->srcSubresource);
    yagl_pack_VkOffset3D(&packed_arg->srcOffset, &arg->srcOffset);
    yagl_pack_VkImageSubresourceLayers(&packed_arg->dstSubresource, &arg->dstSubresource);
    yagl_pack_VkOffset3D(&packed_arg->dstOffset, &arg->dstOffset);
    yagl_pack_VkExtent3D(&packed_arg->extent, &arg->extent);
}

static __inline void yagl_unpack_VkImageCopy(VkImageCopy *arg, const packed_VkImageCopy *packed_arg)
{
    yagl_unpack_VkImageSubresourceLayers(&arg->srcSubresource, &packed_arg->srcSubresource);
    yagl_unpack_VkOffset3D(&arg->srcOffset, &packed_arg->srcOffset);
    yagl_unpack_VkImageSubresourceLayers(&arg->dstSubresource, &packed_arg->dstSubresource);
    yagl_unpack_VkOffset3D(&arg->dstOffset, &packed_arg->dstOffset);
    yagl_unpack_VkExtent3D(&arg->extent, &packed_arg->extent);
}

static __inline void yagl_pack_VkImageSubresourceRange(packed_VkImageSubresourceRange *packed_arg, const VkImageSubresourceRange *arg)
{
    packed_arg->aspectMask = (VkImageAspectFlags)arg->aspectMask;
    packed_arg->baseMipLevel = (uint32_t)arg->baseMipLevel;
    packed_arg->levelCount = (uint32_t)arg->levelCount;
    packed_arg->baseArrayLayer = (uint32_t)arg->baseArrayLayer;
    packed_arg->layerCount = (uint32_t)arg->layerCount;
}

static __inline void yagl_unpack_VkImageSubresourceRange(VkImageSubresourceRange *arg, const packed_VkImageSubresourceRange *packed_arg)
{
    arg->aspectMask = (VkImageAspectFlags)packed_arg->aspectMask;
    arg->baseMipLevel = (uint32_t)packed_arg->baseMipLevel;
    arg->levelCount = (uint32_t)packed_arg->levelCount;
    arg->baseArrayLayer = (uint32_t)packed_arg->baseArrayLayer;
    arg->layerCount = (uint32_t)packed_arg->layerCount;
}

static __inline void yagl_pack_VkImageMemoryBarrier(packed_VkImageMemoryBarrier *packed_arg, const VkImageMemoryBarrier *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->srcAccessMask = (VkAccessFlags)arg->srcAccessMask;
    packed_arg->dstAccessMask = (VkAccessFlags)arg->dstAccessMask;
    packed_arg->oldLayout = (VkImageLayout)arg->oldLayout;
    packed_arg->newLayout = (VkImageLayout)arg->newLayout;
    packed_arg->srcQueueFamilyIndex = (uint32_t)arg->srcQueueFamilyIndex;
    packed_arg->dstQueueFamilyIndex = (uint32_t)arg->dstQueueFamilyIndex;
    packed_arg->image = YAGL_VK_GET_GLOBAL_NAME(VkImage, arg->image);
    yagl_pack_VkImageSubresourceRange(&packed_arg->subresourceRange, &arg->subresourceRange);
}

static __inline void yagl_unpack_VkImageMemoryBarrier(VkImageMemoryBarrier *arg, const packed_VkImageMemoryBarrier *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->srcAccessMask = (VkAccessFlags)packed_arg->srcAccessMask;
    arg->dstAccessMask = (VkAccessFlags)packed_arg->dstAccessMask;
    arg->oldLayout = (VkImageLayout)packed_arg->oldLayout;
    arg->newLayout = (VkImageLayout)packed_arg->newLayout;
    arg->srcQueueFamilyIndex = (uint32_t)packed_arg->srcQueueFamilyIndex;
    arg->dstQueueFamilyIndex = (uint32_t)packed_arg->dstQueueFamilyIndex;
    arg->image = YAGL_VK_GET_HANDLE_NODISP(VkImage, packed_arg->image);
    yagl_unpack_VkImageSubresourceRange(&arg->subresourceRange, &packed_arg->subresourceRange);
}

static __inline void yagl_pack_VkImageResolve(packed_VkImageResolve *packed_arg, const VkImageResolve *arg)
{
    yagl_pack_VkImageSubresourceLayers(&packed_arg->srcSubresource, &arg->srcSubresource);
    yagl_pack_VkOffset3D(&packed_arg->srcOffset, &arg->srcOffset);
    yagl_pack_VkImageSubresourceLayers(&packed_arg->dstSubresource, &arg->dstSubresource);
    yagl_pack_VkOffset3D(&packed_arg->dstOffset, &arg->dstOffset);
    yagl_pack_VkExtent3D(&packed_arg->extent, &arg->extent);
}

static __inline void yagl_unpack_VkImageResolve(VkImageResolve *arg, const packed_VkImageResolve *packed_arg)
{
    yagl_unpack_VkImageSubresourceLayers(&arg->srcSubresource, &packed_arg->srcSubresource);
    yagl_unpack_VkOffset3D(&arg->srcOffset, &packed_arg->srcOffset);
    yagl_unpack_VkImageSubresourceLayers(&arg->dstSubresource, &packed_arg->dstSubresource);
    yagl_unpack_VkOffset3D(&arg->dstOffset, &packed_arg->dstOffset);
    yagl_unpack_VkExtent3D(&arg->extent, &packed_arg->extent);
}

static __inline void yagl_pack_VkImageSubresource(packed_VkImageSubresource *packed_arg, const VkImageSubresource *arg)
{
    packed_arg->aspectMask = (VkImageAspectFlags)arg->aspectMask;
    packed_arg->mipLevel = (uint32_t)arg->mipLevel;
    packed_arg->arrayLayer = (uint32_t)arg->arrayLayer;
}

static __inline void yagl_unpack_VkImageSubresource(VkImageSubresource *arg, const packed_VkImageSubresource *packed_arg)
{
    arg->aspectMask = (VkImageAspectFlags)packed_arg->aspectMask;
    arg->mipLevel = (uint32_t)packed_arg->mipLevel;
    arg->arrayLayer = (uint32_t)packed_arg->arrayLayer;
}

static __inline void yagl_pack_VkImageViewCreateInfo(packed_VkImageViewCreateInfo *packed_arg, const VkImageViewCreateInfo *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->flags = (VkImageViewCreateFlags)arg->flags;
    packed_arg->image = YAGL_VK_GET_GLOBAL_NAME(VkImage, arg->image);
    packed_arg->viewType = (VkImageViewType)arg->viewType;
    packed_arg->format = (VkFormat)arg->format;
    yagl_pack_VkComponentMapping(&packed_arg->components, &arg->components);
    yagl_pack_VkImageSubresourceRange(&packed_arg->subresourceRange, &arg->subresourceRange);
}

static __inline void yagl_unpack_VkImageViewCreateInfo(VkImageViewCreateInfo *arg, const packed_VkImageViewCreateInfo *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->flags = (VkImageViewCreateFlags)packed_arg->flags;
    arg->image = YAGL_VK_GET_HANDLE_NODISP(VkImage, packed_arg->image);
    arg->viewType = (VkImageViewType)packed_arg->viewType;
    arg->format = (VkFormat)packed_arg->format;
    yagl_unpack_VkComponentMapping(&arg->components, &packed_arg->components);
    yagl_unpack_VkImageSubresourceRange(&arg->subresourceRange, &packed_arg->subresourceRange);
}

static __inline void yagl_pack_VkLayerProperties(packed_VkLayerProperties *packed_arg, const VkLayerProperties *arg)
{
    memcpy(&packed_arg->layerName[0], &arg->layerName[0], sizeof(char) * VK_MAX_EXTENSION_NAME_SIZE);
    packed_arg->specVersion = (uint32_t)arg->specVersion;
    packed_arg->implementationVersion = (uint32_t)arg->implementationVersion;
    memcpy(&packed_arg->description[0], &arg->description[0], sizeof(char) * VK_MAX_DESCRIPTION_SIZE);
}

static __inline void yagl_unpack_VkLayerProperties(VkLayerProperties *arg, const packed_VkLayerProperties *packed_arg)
{
    memcpy(&arg->layerName[0], &packed_arg->layerName[0], sizeof(char) * VK_MAX_EXTENSION_NAME_SIZE);
    arg->specVersion = (uint32_t)packed_arg->specVersion;
    arg->implementationVersion = (uint32_t)packed_arg->implementationVersion;
    memcpy(&arg->description[0], &packed_arg->description[0], sizeof(char) * VK_MAX_DESCRIPTION_SIZE);
}

static __inline void yagl_pack_VkMappedMemoryRange(packed_VkMappedMemoryRange *packed_arg, const VkMappedMemoryRange *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->memory = YAGL_VK_GET_GLOBAL_NAME(VkDeviceMemory, arg->memory);
    packed_arg->offset = (VkDeviceSize)arg->offset;
    packed_arg->size = (VkDeviceSize)arg->size;
}

static __inline void yagl_unpack_VkMappedMemoryRange(VkMappedMemoryRange *arg, const packed_VkMappedMemoryRange *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->memory = YAGL_VK_GET_HANDLE_NODISP(VkDeviceMemory, packed_arg->memory);
    arg->offset = (VkDeviceSize)packed_arg->offset;
    arg->size = (VkDeviceSize)packed_arg->size;
}

static __inline void yagl_pack_VkMemoryAllocateInfo(packed_VkMemoryAllocateInfo *packed_arg, const VkMemoryAllocateInfo *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->allocationSize = (VkDeviceSize)arg->allocationSize;
    packed_arg->memoryTypeIndex = (uint32_t)arg->memoryTypeIndex;
}

static __inline void yagl_unpack_VkMemoryAllocateInfo(VkMemoryAllocateInfo *arg, const packed_VkMemoryAllocateInfo *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->allocationSize = (VkDeviceSize)packed_arg->allocationSize;
    arg->memoryTypeIndex = (uint32_t)packed_arg->memoryTypeIndex;
}

static __inline void yagl_pack_VkMemoryBarrier(packed_VkMemoryBarrier *packed_arg, const VkMemoryBarrier *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->srcAccessMask = (VkAccessFlags)arg->srcAccessMask;
    packed_arg->dstAccessMask = (VkAccessFlags)arg->dstAccessMask;
}

static __inline void yagl_unpack_VkMemoryBarrier(VkMemoryBarrier *arg, const packed_VkMemoryBarrier *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->srcAccessMask = (VkAccessFlags)packed_arg->srcAccessMask;
    arg->dstAccessMask = (VkAccessFlags)packed_arg->dstAccessMask;
}

static __inline void yagl_pack_VkMemoryHeap(packed_VkMemoryHeap *packed_arg, const VkMemoryHeap *arg)
{
    packed_arg->size = (VkDeviceSize)arg->size;
    packed_arg->flags = (VkMemoryHeapFlags)arg->flags;
}

static __inline void yagl_unpack_VkMemoryHeap(VkMemoryHeap *arg, const packed_VkMemoryHeap *packed_arg)
{
    arg->size = (VkDeviceSize)packed_arg->size;
    arg->flags = (VkMemoryHeapFlags)packed_arg->flags;
}

static __inline void yagl_pack_VkMemoryRequirements(packed_VkMemoryRequirements *packed_arg, const VkMemoryRequirements *arg)
{
    packed_arg->size = (VkDeviceSize)arg->size;
    packed_arg->alignment = (VkDeviceSize)arg->alignment;
    packed_arg->memoryTypeBits = (uint32_t)arg->memoryTypeBits;
}

static __inline void yagl_unpack_VkMemoryRequirements(VkMemoryRequirements *arg, const packed_VkMemoryRequirements *packed_arg)
{
    arg->size = (VkDeviceSize)packed_arg->size;
    arg->alignment = (VkDeviceSize)packed_arg->alignment;
    arg->memoryTypeBits = (uint32_t)packed_arg->memoryTypeBits;
}

static __inline void yagl_pack_VkMemoryType(packed_VkMemoryType *packed_arg, const VkMemoryType *arg)
{
    packed_arg->propertyFlags = (VkMemoryPropertyFlags)arg->propertyFlags;
    packed_arg->heapIndex = (uint32_t)arg->heapIndex;
}

static __inline void yagl_unpack_VkMemoryType(VkMemoryType *arg, const packed_VkMemoryType *packed_arg)
{
    arg->propertyFlags = (VkMemoryPropertyFlags)packed_arg->propertyFlags;
    arg->heapIndex = (uint32_t)packed_arg->heapIndex;
}

static __inline void yagl_pack_VkPhysicalDeviceFeatures(packed_VkPhysicalDeviceFeatures *packed_arg, const VkPhysicalDeviceFeatures *arg)
{
    packed_arg->robustBufferAccess = (VkBool32)arg->robustBufferAccess;
    packed_arg->fullDrawIndexUint32 = (VkBool32)arg->fullDrawIndexUint32;
    packed_arg->imageCubeArray = (VkBool32)arg->imageCubeArray;
    packed_arg->independentBlend = (VkBool32)arg->independentBlend;
    packed_arg->geometryShader = (VkBool32)arg->geometryShader;
    packed_arg->tessellationShader = (VkBool32)arg->tessellationShader;
    packed_arg->sampleRateShading = (VkBool32)arg->sampleRateShading;
    packed_arg->dualSrcBlend = (VkBool32)arg->dualSrcBlend;
    packed_arg->logicOp = (VkBool32)arg->logicOp;
    packed_arg->multiDrawIndirect = (VkBool32)arg->multiDrawIndirect;
    packed_arg->drawIndirectFirstInstance = (VkBool32)arg->drawIndirectFirstInstance;
    packed_arg->depthClamp = (VkBool32)arg->depthClamp;
    packed_arg->depthBiasClamp = (VkBool32)arg->depthBiasClamp;
    packed_arg->fillModeNonSolid = (VkBool32)arg->fillModeNonSolid;
    packed_arg->depthBounds = (VkBool32)arg->depthBounds;
    packed_arg->wideLines = (VkBool32)arg->wideLines;
    packed_arg->largePoints = (VkBool32)arg->largePoints;
    packed_arg->alphaToOne = (VkBool32)arg->alphaToOne;
    packed_arg->multiViewport = (VkBool32)arg->multiViewport;
    packed_arg->samplerAnisotropy = (VkBool32)arg->samplerAnisotropy;
    packed_arg->textureCompressionETC2 = (VkBool32)arg->textureCompressionETC2;
    packed_arg->textureCompressionASTC_LDR = (VkBool32)arg->textureCompressionASTC_LDR;
    packed_arg->textureCompressionBC = (VkBool32)arg->textureCompressionBC;
    packed_arg->occlusionQueryPrecise = (VkBool32)arg->occlusionQueryPrecise;
    packed_arg->pipelineStatisticsQuery = (VkBool32)arg->pipelineStatisticsQuery;
    packed_arg->vertexPipelineStoresAndAtomics = (VkBool32)arg->vertexPipelineStoresAndAtomics;
    packed_arg->fragmentStoresAndAtomics = (VkBool32)arg->fragmentStoresAndAtomics;
    packed_arg->shaderTessellationAndGeometryPointSize = (VkBool32)arg->shaderTessellationAndGeometryPointSize;
    packed_arg->shaderImageGatherExtended = (VkBool32)arg->shaderImageGatherExtended;
    packed_arg->shaderStorageImageExtendedFormats = (VkBool32)arg->shaderStorageImageExtendedFormats;
    packed_arg->shaderStorageImageMultisample = (VkBool32)arg->shaderStorageImageMultisample;
    packed_arg->shaderStorageImageReadWithoutFormat = (VkBool32)arg->shaderStorageImageReadWithoutFormat;
    packed_arg->shaderStorageImageWriteWithoutFormat = (VkBool32)arg->shaderStorageImageWriteWithoutFormat;
    packed_arg->shaderUniformBufferArrayDynamicIndexing = (VkBool32)arg->shaderUniformBufferArrayDynamicIndexing;
    packed_arg->shaderSampledImageArrayDynamicIndexing = (VkBool32)arg->shaderSampledImageArrayDynamicIndexing;
    packed_arg->shaderStorageBufferArrayDynamicIndexing = (VkBool32)arg->shaderStorageBufferArrayDynamicIndexing;
    packed_arg->shaderStorageImageArrayDynamicIndexing = (VkBool32)arg->shaderStorageImageArrayDynamicIndexing;
    packed_arg->shaderClipDistance = (VkBool32)arg->shaderClipDistance;
    packed_arg->shaderCullDistance = (VkBool32)arg->shaderCullDistance;
    packed_arg->shaderFloat64 = (VkBool32)arg->shaderFloat64;
    packed_arg->shaderInt64 = (VkBool32)arg->shaderInt64;
    packed_arg->shaderInt16 = (VkBool32)arg->shaderInt16;
    packed_arg->shaderResourceResidency = (VkBool32)arg->shaderResourceResidency;
    packed_arg->shaderResourceMinLod = (VkBool32)arg->shaderResourceMinLod;
    packed_arg->sparseBinding = (VkBool32)arg->sparseBinding;
    packed_arg->sparseResidencyBuffer = (VkBool32)arg->sparseResidencyBuffer;
    packed_arg->sparseResidencyImage2D = (VkBool32)arg->sparseResidencyImage2D;
    packed_arg->sparseResidencyImage3D = (VkBool32)arg->sparseResidencyImage3D;
    packed_arg->sparseResidency2Samples = (VkBool32)arg->sparseResidency2Samples;
    packed_arg->sparseResidency4Samples = (VkBool32)arg->sparseResidency4Samples;
    packed_arg->sparseResidency8Samples = (VkBool32)arg->sparseResidency8Samples;
    packed_arg->sparseResidency16Samples = (VkBool32)arg->sparseResidency16Samples;
    packed_arg->sparseResidencyAliased = (VkBool32)arg->sparseResidencyAliased;
    packed_arg->variableMultisampleRate = (VkBool32)arg->variableMultisampleRate;
    packed_arg->inheritedQueries = (VkBool32)arg->inheritedQueries;
}

static __inline void yagl_unpack_VkPhysicalDeviceFeatures(VkPhysicalDeviceFeatures *arg, const packed_VkPhysicalDeviceFeatures *packed_arg)
{
    arg->robustBufferAccess = (VkBool32)packed_arg->robustBufferAccess;
    arg->fullDrawIndexUint32 = (VkBool32)packed_arg->fullDrawIndexUint32;
    arg->imageCubeArray = (VkBool32)packed_arg->imageCubeArray;
    arg->independentBlend = (VkBool32)packed_arg->independentBlend;
    arg->geometryShader = (VkBool32)packed_arg->geometryShader;
    arg->tessellationShader = (VkBool32)packed_arg->tessellationShader;
    arg->sampleRateShading = (VkBool32)packed_arg->sampleRateShading;
    arg->dualSrcBlend = (VkBool32)packed_arg->dualSrcBlend;
    arg->logicOp = (VkBool32)packed_arg->logicOp;
    arg->multiDrawIndirect = (VkBool32)packed_arg->multiDrawIndirect;
    arg->drawIndirectFirstInstance = (VkBool32)packed_arg->drawIndirectFirstInstance;
    arg->depthClamp = (VkBool32)packed_arg->depthClamp;
    arg->depthBiasClamp = (VkBool32)packed_arg->depthBiasClamp;
    arg->fillModeNonSolid = (VkBool32)packed_arg->fillModeNonSolid;
    arg->depthBounds = (VkBool32)packed_arg->depthBounds;
    arg->wideLines = (VkBool32)packed_arg->wideLines;
    arg->largePoints = (VkBool32)packed_arg->largePoints;
    arg->alphaToOne = (VkBool32)packed_arg->alphaToOne;
    arg->multiViewport = (VkBool32)packed_arg->multiViewport;
    arg->samplerAnisotropy = (VkBool32)packed_arg->samplerAnisotropy;
    arg->textureCompressionETC2 = (VkBool32)packed_arg->textureCompressionETC2;
    arg->textureCompressionASTC_LDR = (VkBool32)packed_arg->textureCompressionASTC_LDR;
    arg->textureCompressionBC = (VkBool32)packed_arg->textureCompressionBC;
    arg->occlusionQueryPrecise = (VkBool32)packed_arg->occlusionQueryPrecise;
    arg->pipelineStatisticsQuery = (VkBool32)packed_arg->pipelineStatisticsQuery;
    arg->vertexPipelineStoresAndAtomics = (VkBool32)packed_arg->vertexPipelineStoresAndAtomics;
    arg->fragmentStoresAndAtomics = (VkBool32)packed_arg->fragmentStoresAndAtomics;
    arg->shaderTessellationAndGeometryPointSize = (VkBool32)packed_arg->shaderTessellationAndGeometryPointSize;
    arg->shaderImageGatherExtended = (VkBool32)packed_arg->shaderImageGatherExtended;
    arg->shaderStorageImageExtendedFormats = (VkBool32)packed_arg->shaderStorageImageExtendedFormats;
    arg->shaderStorageImageMultisample = (VkBool32)packed_arg->shaderStorageImageMultisample;
    arg->shaderStorageImageReadWithoutFormat = (VkBool32)packed_arg->shaderStorageImageReadWithoutFormat;
    arg->shaderStorageImageWriteWithoutFormat = (VkBool32)packed_arg->shaderStorageImageWriteWithoutFormat;
    arg->shaderUniformBufferArrayDynamicIndexing = (VkBool32)packed_arg->shaderUniformBufferArrayDynamicIndexing;
    arg->shaderSampledImageArrayDynamicIndexing = (VkBool32)packed_arg->shaderSampledImageArrayDynamicIndexing;
    arg->shaderStorageBufferArrayDynamicIndexing = (VkBool32)packed_arg->shaderStorageBufferArrayDynamicIndexing;
    arg->shaderStorageImageArrayDynamicIndexing = (VkBool32)packed_arg->shaderStorageImageArrayDynamicIndexing;
    arg->shaderClipDistance = (VkBool32)packed_arg->shaderClipDistance;
    arg->shaderCullDistance = (VkBool32)packed_arg->shaderCullDistance;
    arg->shaderFloat64 = (VkBool32)packed_arg->shaderFloat64;
    arg->shaderInt64 = (VkBool32)packed_arg->shaderInt64;
    arg->shaderInt16 = (VkBool32)packed_arg->shaderInt16;
    arg->shaderResourceResidency = (VkBool32)packed_arg->shaderResourceResidency;
    arg->shaderResourceMinLod = (VkBool32)packed_arg->shaderResourceMinLod;
    arg->sparseBinding = (VkBool32)packed_arg->sparseBinding;
    arg->sparseResidencyBuffer = (VkBool32)packed_arg->sparseResidencyBuffer;
    arg->sparseResidencyImage2D = (VkBool32)packed_arg->sparseResidencyImage2D;
    arg->sparseResidencyImage3D = (VkBool32)packed_arg->sparseResidencyImage3D;
    arg->sparseResidency2Samples = (VkBool32)packed_arg->sparseResidency2Samples;
    arg->sparseResidency4Samples = (VkBool32)packed_arg->sparseResidency4Samples;
    arg->sparseResidency8Samples = (VkBool32)packed_arg->sparseResidency8Samples;
    arg->sparseResidency16Samples = (VkBool32)packed_arg->sparseResidency16Samples;
    arg->sparseResidencyAliased = (VkBool32)packed_arg->sparseResidencyAliased;
    arg->variableMultisampleRate = (VkBool32)packed_arg->variableMultisampleRate;
    arg->inheritedQueries = (VkBool32)packed_arg->inheritedQueries;
}

static __inline void yagl_pack_VkPhysicalDeviceLimits(packed_VkPhysicalDeviceLimits *packed_arg, const VkPhysicalDeviceLimits *arg)
{
    packed_arg->maxImageDimension1D = (uint32_t)arg->maxImageDimension1D;
    packed_arg->maxImageDimension2D = (uint32_t)arg->maxImageDimension2D;
    packed_arg->maxImageDimension3D = (uint32_t)arg->maxImageDimension3D;
    packed_arg->maxImageDimensionCube = (uint32_t)arg->maxImageDimensionCube;
    packed_arg->maxImageArrayLayers = (uint32_t)arg->maxImageArrayLayers;
    packed_arg->maxTexelBufferElements = (uint32_t)arg->maxTexelBufferElements;
    packed_arg->maxUniformBufferRange = (uint32_t)arg->maxUniformBufferRange;
    packed_arg->maxStorageBufferRange = (uint32_t)arg->maxStorageBufferRange;
    packed_arg->maxPushConstantsSize = (uint32_t)arg->maxPushConstantsSize;
    packed_arg->maxMemoryAllocationCount = (uint32_t)arg->maxMemoryAllocationCount;
    packed_arg->maxSamplerAllocationCount = (uint32_t)arg->maxSamplerAllocationCount;
    packed_arg->bufferImageGranularity = (VkDeviceSize)arg->bufferImageGranularity;
    packed_arg->sparseAddressSpaceSize = (VkDeviceSize)arg->sparseAddressSpaceSize;
    packed_arg->maxBoundDescriptorSets = (uint32_t)arg->maxBoundDescriptorSets;
    packed_arg->maxPerStageDescriptorSamplers = (uint32_t)arg->maxPerStageDescriptorSamplers;
    packed_arg->maxPerStageDescriptorUniformBuffers = (uint32_t)arg->maxPerStageDescriptorUniformBuffers;
    packed_arg->maxPerStageDescriptorStorageBuffers = (uint32_t)arg->maxPerStageDescriptorStorageBuffers;
    packed_arg->maxPerStageDescriptorSampledImages = (uint32_t)arg->maxPerStageDescriptorSampledImages;
    packed_arg->maxPerStageDescriptorStorageImages = (uint32_t)arg->maxPerStageDescriptorStorageImages;
    packed_arg->maxPerStageDescriptorInputAttachments = (uint32_t)arg->maxPerStageDescriptorInputAttachments;
    packed_arg->maxPerStageResources = (uint32_t)arg->maxPerStageResources;
    packed_arg->maxDescriptorSetSamplers = (uint32_t)arg->maxDescriptorSetSamplers;
    packed_arg->maxDescriptorSetUniformBuffers = (uint32_t)arg->maxDescriptorSetUniformBuffers;
    packed_arg->maxDescriptorSetUniformBuffersDynamic = (uint32_t)arg->maxDescriptorSetUniformBuffersDynamic;
    packed_arg->maxDescriptorSetStorageBuffers = (uint32_t)arg->maxDescriptorSetStorageBuffers;
    packed_arg->maxDescriptorSetStorageBuffersDynamic = (uint32_t)arg->maxDescriptorSetStorageBuffersDynamic;
    packed_arg->maxDescriptorSetSampledImages = (uint32_t)arg->maxDescriptorSetSampledImages;
    packed_arg->maxDescriptorSetStorageImages = (uint32_t)arg->maxDescriptorSetStorageImages;
    packed_arg->maxDescriptorSetInputAttachments = (uint32_t)arg->maxDescriptorSetInputAttachments;
    packed_arg->maxVertexInputAttributes = (uint32_t)arg->maxVertexInputAttributes;
    packed_arg->maxVertexInputBindings = (uint32_t)arg->maxVertexInputBindings;
    packed_arg->maxVertexInputAttributeOffset = (uint32_t)arg->maxVertexInputAttributeOffset;
    packed_arg->maxVertexInputBindingStride = (uint32_t)arg->maxVertexInputBindingStride;
    packed_arg->maxVertexOutputComponents = (uint32_t)arg->maxVertexOutputComponents;
    packed_arg->maxTessellationGenerationLevel = (uint32_t)arg->maxTessellationGenerationLevel;
    packed_arg->maxTessellationPatchSize = (uint32_t)arg->maxTessellationPatchSize;
    packed_arg->maxTessellationControlPerVertexInputComponents = (uint32_t)arg->maxTessellationControlPerVertexInputComponents;
    packed_arg->maxTessellationControlPerVertexOutputComponents = (uint32_t)arg->maxTessellationControlPerVertexOutputComponents;
    packed_arg->maxTessellationControlPerPatchOutputComponents = (uint32_t)arg->maxTessellationControlPerPatchOutputComponents;
    packed_arg->maxTessellationControlTotalOutputComponents = (uint32_t)arg->maxTessellationControlTotalOutputComponents;
    packed_arg->maxTessellationEvaluationInputComponents = (uint32_t)arg->maxTessellationEvaluationInputComponents;
    packed_arg->maxTessellationEvaluationOutputComponents = (uint32_t)arg->maxTessellationEvaluationOutputComponents;
    packed_arg->maxGeometryShaderInvocations = (uint32_t)arg->maxGeometryShaderInvocations;
    packed_arg->maxGeometryInputComponents = (uint32_t)arg->maxGeometryInputComponents;
    packed_arg->maxGeometryOutputComponents = (uint32_t)arg->maxGeometryOutputComponents;
    packed_arg->maxGeometryOutputVertices = (uint32_t)arg->maxGeometryOutputVertices;
    packed_arg->maxGeometryTotalOutputComponents = (uint32_t)arg->maxGeometryTotalOutputComponents;
    packed_arg->maxFragmentInputComponents = (uint32_t)arg->maxFragmentInputComponents;
    packed_arg->maxFragmentOutputAttachments = (uint32_t)arg->maxFragmentOutputAttachments;
    packed_arg->maxFragmentDualSrcAttachments = (uint32_t)arg->maxFragmentDualSrcAttachments;
    packed_arg->maxFragmentCombinedOutputResources = (uint32_t)arg->maxFragmentCombinedOutputResources;
    packed_arg->maxComputeSharedMemorySize = (uint32_t)arg->maxComputeSharedMemorySize;
    memcpy(&packed_arg->maxComputeWorkGroupCount[0], &arg->maxComputeWorkGroupCount[0], sizeof(uint32_t) * 3);
    packed_arg->maxComputeWorkGroupInvocations = (uint32_t)arg->maxComputeWorkGroupInvocations;
    memcpy(&packed_arg->maxComputeWorkGroupSize[0], &arg->maxComputeWorkGroupSize[0], sizeof(uint32_t) * 3);
    packed_arg->subPixelPrecisionBits = (uint32_t)arg->subPixelPrecisionBits;
    packed_arg->subTexelPrecisionBits = (uint32_t)arg->subTexelPrecisionBits;
    packed_arg->mipmapPrecisionBits = (uint32_t)arg->mipmapPrecisionBits;
    packed_arg->maxDrawIndexedIndexValue = (uint32_t)arg->maxDrawIndexedIndexValue;
    packed_arg->maxDrawIndirectCount = (uint32_t)arg->maxDrawIndirectCount;
    packed_arg->maxSamplerLodBias = (float)arg->maxSamplerLodBias;
    packed_arg->maxSamplerAnisotropy = (float)arg->maxSamplerAnisotropy;
    packed_arg->maxViewports = (uint32_t)arg->maxViewports;
    memcpy(&packed_arg->maxViewportDimensions[0], &arg->maxViewportDimensions[0], sizeof(uint32_t) * 2);
    memcpy(&packed_arg->viewportBoundsRange[0], &arg->viewportBoundsRange[0], sizeof(float) * 2);
    packed_arg->viewportSubPixelBits = (uint32_t)arg->viewportSubPixelBits;
    packed_arg->minMemoryMapAlignment = (uint64_t)arg->minMemoryMapAlignment;
    packed_arg->minTexelBufferOffsetAlignment = (VkDeviceSize)arg->minTexelBufferOffsetAlignment;
    packed_arg->minUniformBufferOffsetAlignment = (VkDeviceSize)arg->minUniformBufferOffsetAlignment;
    packed_arg->minStorageBufferOffsetAlignment = (VkDeviceSize)arg->minStorageBufferOffsetAlignment;
    packed_arg->minTexelOffset = (int32_t)arg->minTexelOffset;
    packed_arg->maxTexelOffset = (uint32_t)arg->maxTexelOffset;
    packed_arg->minTexelGatherOffset = (int32_t)arg->minTexelGatherOffset;
    packed_arg->maxTexelGatherOffset = (uint32_t)arg->maxTexelGatherOffset;
    packed_arg->minInterpolationOffset = (float)arg->minInterpolationOffset;
    packed_arg->maxInterpolationOffset = (float)arg->maxInterpolationOffset;
    packed_arg->subPixelInterpolationOffsetBits = (uint32_t)arg->subPixelInterpolationOffsetBits;
    packed_arg->maxFramebufferWidth = (uint32_t)arg->maxFramebufferWidth;
    packed_arg->maxFramebufferHeight = (uint32_t)arg->maxFramebufferHeight;
    packed_arg->maxFramebufferLayers = (uint32_t)arg->maxFramebufferLayers;
    packed_arg->framebufferColorSampleCounts = (VkSampleCountFlags)arg->framebufferColorSampleCounts;
    packed_arg->framebufferDepthSampleCounts = (VkSampleCountFlags)arg->framebufferDepthSampleCounts;
    packed_arg->framebufferStencilSampleCounts = (VkSampleCountFlags)arg->framebufferStencilSampleCounts;
    packed_arg->framebufferNoAttachmentsSampleCounts = (VkSampleCountFlags)arg->framebufferNoAttachmentsSampleCounts;
    packed_arg->maxColorAttachments = (uint32_t)arg->maxColorAttachments;
    packed_arg->sampledImageColorSampleCounts = (VkSampleCountFlags)arg->sampledImageColorSampleCounts;
    packed_arg->sampledImageIntegerSampleCounts = (VkSampleCountFlags)arg->sampledImageIntegerSampleCounts;
    packed_arg->sampledImageDepthSampleCounts = (VkSampleCountFlags)arg->sampledImageDepthSampleCounts;
    packed_arg->sampledImageStencilSampleCounts = (VkSampleCountFlags)arg->sampledImageStencilSampleCounts;
    packed_arg->storageImageSampleCounts = (VkSampleCountFlags)arg->storageImageSampleCounts;
    packed_arg->maxSampleMaskWords = (uint32_t)arg->maxSampleMaskWords;
    packed_arg->timestampComputeAndGraphics = (VkBool32)arg->timestampComputeAndGraphics;
    packed_arg->timestampPeriod = (float)arg->timestampPeriod;
    packed_arg->maxClipDistances = (uint32_t)arg->maxClipDistances;
    packed_arg->maxCullDistances = (uint32_t)arg->maxCullDistances;
    packed_arg->maxCombinedClipAndCullDistances = (uint32_t)arg->maxCombinedClipAndCullDistances;
    packed_arg->discreteQueuePriorities = (uint32_t)arg->discreteQueuePriorities;
    memcpy(&packed_arg->pointSizeRange[0], &arg->pointSizeRange[0], sizeof(float) * 2);
    memcpy(&packed_arg->lineWidthRange[0], &arg->lineWidthRange[0], sizeof(float) * 2);
    packed_arg->pointSizeGranularity = (float)arg->pointSizeGranularity;
    packed_arg->lineWidthGranularity = (float)arg->lineWidthGranularity;
    packed_arg->strictLines = (VkBool32)arg->strictLines;
    packed_arg->standardSampleLocations = (VkBool32)arg->standardSampleLocations;
    packed_arg->optimalBufferCopyOffsetAlignment = (VkDeviceSize)arg->optimalBufferCopyOffsetAlignment;
    packed_arg->optimalBufferCopyRowPitchAlignment = (VkDeviceSize)arg->optimalBufferCopyRowPitchAlignment;
    packed_arg->nonCoherentAtomSize = (VkDeviceSize)arg->nonCoherentAtomSize;
}

static __inline void yagl_unpack_VkPhysicalDeviceLimits(VkPhysicalDeviceLimits *arg, const packed_VkPhysicalDeviceLimits *packed_arg)
{
    arg->maxImageDimension1D = (uint32_t)packed_arg->maxImageDimension1D;
    arg->maxImageDimension2D = (uint32_t)packed_arg->maxImageDimension2D;
    arg->maxImageDimension3D = (uint32_t)packed_arg->maxImageDimension3D;
    arg->maxImageDimensionCube = (uint32_t)packed_arg->maxImageDimensionCube;
    arg->maxImageArrayLayers = (uint32_t)packed_arg->maxImageArrayLayers;
    arg->maxTexelBufferElements = (uint32_t)packed_arg->maxTexelBufferElements;
    arg->maxUniformBufferRange = (uint32_t)packed_arg->maxUniformBufferRange;
    arg->maxStorageBufferRange = (uint32_t)packed_arg->maxStorageBufferRange;
    arg->maxPushConstantsSize = (uint32_t)packed_arg->maxPushConstantsSize;
    arg->maxMemoryAllocationCount = (uint32_t)packed_arg->maxMemoryAllocationCount;
    arg->maxSamplerAllocationCount = (uint32_t)packed_arg->maxSamplerAllocationCount;
    arg->bufferImageGranularity = (VkDeviceSize)packed_arg->bufferImageGranularity;
    arg->sparseAddressSpaceSize = (VkDeviceSize)packed_arg->sparseAddressSpaceSize;
    arg->maxBoundDescriptorSets = (uint32_t)packed_arg->maxBoundDescriptorSets;
    arg->maxPerStageDescriptorSamplers = (uint32_t)packed_arg->maxPerStageDescriptorSamplers;
    arg->maxPerStageDescriptorUniformBuffers = (uint32_t)packed_arg->maxPerStageDescriptorUniformBuffers;
    arg->maxPerStageDescriptorStorageBuffers = (uint32_t)packed_arg->maxPerStageDescriptorStorageBuffers;
    arg->maxPerStageDescriptorSampledImages = (uint32_t)packed_arg->maxPerStageDescriptorSampledImages;
    arg->maxPerStageDescriptorStorageImages = (uint32_t)packed_arg->maxPerStageDescriptorStorageImages;
    arg->maxPerStageDescriptorInputAttachments = (uint32_t)packed_arg->maxPerStageDescriptorInputAttachments;
    arg->maxPerStageResources = (uint32_t)packed_arg->maxPerStageResources;
    arg->maxDescriptorSetSamplers = (uint32_t)packed_arg->maxDescriptorSetSamplers;
    arg->maxDescriptorSetUniformBuffers = (uint32_t)packed_arg->maxDescriptorSetUniformBuffers;
    arg->maxDescriptorSetUniformBuffersDynamic = (uint32_t)packed_arg->maxDescriptorSetUniformBuffersDynamic;
    arg->maxDescriptorSetStorageBuffers = (uint32_t)packed_arg->maxDescriptorSetStorageBuffers;
    arg->maxDescriptorSetStorageBuffersDynamic = (uint32_t)packed_arg->maxDescriptorSetStorageBuffersDynamic;
    arg->maxDescriptorSetSampledImages = (uint32_t)packed_arg->maxDescriptorSetSampledImages;
    arg->maxDescriptorSetStorageImages = (uint32_t)packed_arg->maxDescriptorSetStorageImages;
    arg->maxDescriptorSetInputAttachments = (uint32_t)packed_arg->maxDescriptorSetInputAttachments;
    arg->maxVertexInputAttributes = (uint32_t)packed_arg->maxVertexInputAttributes;
    arg->maxVertexInputBindings = (uint32_t)packed_arg->maxVertexInputBindings;
    arg->maxVertexInputAttributeOffset = (uint32_t)packed_arg->maxVertexInputAttributeOffset;
    arg->maxVertexInputBindingStride = (uint32_t)packed_arg->maxVertexInputBindingStride;
    arg->maxVertexOutputComponents = (uint32_t)packed_arg->maxVertexOutputComponents;
    arg->maxTessellationGenerationLevel = (uint32_t)packed_arg->maxTessellationGenerationLevel;
    arg->maxTessellationPatchSize = (uint32_t)packed_arg->maxTessellationPatchSize;
    arg->maxTessellationControlPerVertexInputComponents = (uint32_t)packed_arg->maxTessellationControlPerVertexInputComponents;
    arg->maxTessellationControlPerVertexOutputComponents = (uint32_t)packed_arg->maxTessellationControlPerVertexOutputComponents;
    arg->maxTessellationControlPerPatchOutputComponents = (uint32_t)packed_arg->maxTessellationControlPerPatchOutputComponents;
    arg->maxTessellationControlTotalOutputComponents = (uint32_t)packed_arg->maxTessellationControlTotalOutputComponents;
    arg->maxTessellationEvaluationInputComponents = (uint32_t)packed_arg->maxTessellationEvaluationInputComponents;
    arg->maxTessellationEvaluationOutputComponents = (uint32_t)packed_arg->maxTessellationEvaluationOutputComponents;
    arg->maxGeometryShaderInvocations = (uint32_t)packed_arg->maxGeometryShaderInvocations;
    arg->maxGeometryInputComponents = (uint32_t)packed_arg->maxGeometryInputComponents;
    arg->maxGeometryOutputComponents = (uint32_t)packed_arg->maxGeometryOutputComponents;
    arg->maxGeometryOutputVertices = (uint32_t)packed_arg->maxGeometryOutputVertices;
    arg->maxGeometryTotalOutputComponents = (uint32_t)packed_arg->maxGeometryTotalOutputComponents;
    arg->maxFragmentInputComponents = (uint32_t)packed_arg->maxFragmentInputComponents;
    arg->maxFragmentOutputAttachments = (uint32_t)packed_arg->maxFragmentOutputAttachments;
    arg->maxFragmentDualSrcAttachments = (uint32_t)packed_arg->maxFragmentDualSrcAttachments;
    arg->maxFragmentCombinedOutputResources = (uint32_t)packed_arg->maxFragmentCombinedOutputResources;
    arg->maxComputeSharedMemorySize = (uint32_t)packed_arg->maxComputeSharedMemorySize;
    memcpy(&arg->maxComputeWorkGroupCount[0], &packed_arg->maxComputeWorkGroupCount[0], sizeof(uint32_t) * 3);
    arg->maxComputeWorkGroupInvocations = (uint32_t)packed_arg->maxComputeWorkGroupInvocations;
    memcpy(&arg->maxComputeWorkGroupSize[0], &packed_arg->maxComputeWorkGroupSize[0], sizeof(uint32_t) * 3);
    arg->subPixelPrecisionBits = (uint32_t)packed_arg->subPixelPrecisionBits;
    arg->subTexelPrecisionBits = (uint32_t)packed_arg->subTexelPrecisionBits;
    arg->mipmapPrecisionBits = (uint32_t)packed_arg->mipmapPrecisionBits;
    arg->maxDrawIndexedIndexValue = (uint32_t)packed_arg->maxDrawIndexedIndexValue;
    arg->maxDrawIndirectCount = (uint32_t)packed_arg->maxDrawIndirectCount;
    arg->maxSamplerLodBias = (float)packed_arg->maxSamplerLodBias;
    arg->maxSamplerAnisotropy = (float)packed_arg->maxSamplerAnisotropy;
    arg->maxViewports = (uint32_t)packed_arg->maxViewports;
    memcpy(&arg->maxViewportDimensions[0], &packed_arg->maxViewportDimensions[0], sizeof(uint32_t) * 2);
    memcpy(&arg->viewportBoundsRange[0], &packed_arg->viewportBoundsRange[0], sizeof(float) * 2);
    arg->viewportSubPixelBits = (uint32_t)packed_arg->viewportSubPixelBits;
    arg->minMemoryMapAlignment = (size_t)packed_arg->minMemoryMapAlignment;
    arg->minTexelBufferOffsetAlignment = (VkDeviceSize)packed_arg->minTexelBufferOffsetAlignment;
    arg->minUniformBufferOffsetAlignment = (VkDeviceSize)packed_arg->minUniformBufferOffsetAlignment;
    arg->minStorageBufferOffsetAlignment = (VkDeviceSize)packed_arg->minStorageBufferOffsetAlignment;
    arg->minTexelOffset = (int32_t)packed_arg->minTexelOffset;
    arg->maxTexelOffset = (uint32_t)packed_arg->maxTexelOffset;
    arg->minTexelGatherOffset = (int32_t)packed_arg->minTexelGatherOffset;
    arg->maxTexelGatherOffset = (uint32_t)packed_arg->maxTexelGatherOffset;
    arg->minInterpolationOffset = (float)packed_arg->minInterpolationOffset;
    arg->maxInterpolationOffset = (float)packed_arg->maxInterpolationOffset;
    arg->subPixelInterpolationOffsetBits = (uint32_t)packed_arg->subPixelInterpolationOffsetBits;
    arg->maxFramebufferWidth = (uint32_t)packed_arg->maxFramebufferWidth;
    arg->maxFramebufferHeight = (uint32_t)packed_arg->maxFramebufferHeight;
    arg->maxFramebufferLayers = (uint32_t)packed_arg->maxFramebufferLayers;
    arg->framebufferColorSampleCounts = (VkSampleCountFlags)packed_arg->framebufferColorSampleCounts;
    arg->framebufferDepthSampleCounts = (VkSampleCountFlags)packed_arg->framebufferDepthSampleCounts;
    arg->framebufferStencilSampleCounts = (VkSampleCountFlags)packed_arg->framebufferStencilSampleCounts;
    arg->framebufferNoAttachmentsSampleCounts = (VkSampleCountFlags)packed_arg->framebufferNoAttachmentsSampleCounts;
    arg->maxColorAttachments = (uint32_t)packed_arg->maxColorAttachments;
    arg->sampledImageColorSampleCounts = (VkSampleCountFlags)packed_arg->sampledImageColorSampleCounts;
    arg->sampledImageIntegerSampleCounts = (VkSampleCountFlags)packed_arg->sampledImageIntegerSampleCounts;
    arg->sampledImageDepthSampleCounts = (VkSampleCountFlags)packed_arg->sampledImageDepthSampleCounts;
    arg->sampledImageStencilSampleCounts = (VkSampleCountFlags)packed_arg->sampledImageStencilSampleCounts;
    arg->storageImageSampleCounts = (VkSampleCountFlags)packed_arg->storageImageSampleCounts;
    arg->maxSampleMaskWords = (uint32_t)packed_arg->maxSampleMaskWords;
    arg->timestampComputeAndGraphics = (VkBool32)packed_arg->timestampComputeAndGraphics;
    arg->timestampPeriod = (float)packed_arg->timestampPeriod;
    arg->maxClipDistances = (uint32_t)packed_arg->maxClipDistances;
    arg->maxCullDistances = (uint32_t)packed_arg->maxCullDistances;
    arg->maxCombinedClipAndCullDistances = (uint32_t)packed_arg->maxCombinedClipAndCullDistances;
    arg->discreteQueuePriorities = (uint32_t)packed_arg->discreteQueuePriorities;
    memcpy(&arg->pointSizeRange[0], &packed_arg->pointSizeRange[0], sizeof(float) * 2);
    memcpy(&arg->lineWidthRange[0], &packed_arg->lineWidthRange[0], sizeof(float) * 2);
    arg->pointSizeGranularity = (float)packed_arg->pointSizeGranularity;
    arg->lineWidthGranularity = (float)packed_arg->lineWidthGranularity;
    arg->strictLines = (VkBool32)packed_arg->strictLines;
    arg->standardSampleLocations = (VkBool32)packed_arg->standardSampleLocations;
    arg->optimalBufferCopyOffsetAlignment = (VkDeviceSize)packed_arg->optimalBufferCopyOffsetAlignment;
    arg->optimalBufferCopyRowPitchAlignment = (VkDeviceSize)packed_arg->optimalBufferCopyRowPitchAlignment;
    arg->nonCoherentAtomSize = (VkDeviceSize)packed_arg->nonCoherentAtomSize;
}

static __inline void yagl_pack_VkPhysicalDeviceMemoryProperties(packed_VkPhysicalDeviceMemoryProperties *packed_arg, const VkPhysicalDeviceMemoryProperties *arg)
{
    size_t i0 = 0;
    packed_arg->memoryTypeCount = (uint32_t)arg->memoryTypeCount;

    for (i0 = 0; i0 < VK_MAX_MEMORY_TYPES; ++i0) {
        yagl_pack_VkMemoryType(&packed_arg->memoryTypes[i0], &arg->memoryTypes[i0]);
    }
    packed_arg->memoryHeapCount = (uint32_t)arg->memoryHeapCount;

    for (i0 = 0; i0 < VK_MAX_MEMORY_HEAPS; ++i0) {
        yagl_pack_VkMemoryHeap(&packed_arg->memoryHeaps[i0], &arg->memoryHeaps[i0]);
    }
}

static __inline void yagl_unpack_VkPhysicalDeviceMemoryProperties(VkPhysicalDeviceMemoryProperties *arg, const packed_VkPhysicalDeviceMemoryProperties *packed_arg)
{
    size_t i0 = 0;
    arg->memoryTypeCount = (uint32_t)packed_arg->memoryTypeCount;

    for (i0 = 0; i0 < VK_MAX_MEMORY_TYPES; ++i0) {
        yagl_unpack_VkMemoryType(&arg->memoryTypes[i0], &packed_arg->memoryTypes[i0]);
    }
    arg->memoryHeapCount = (uint32_t)packed_arg->memoryHeapCount;

    for (i0 = 0; i0 < VK_MAX_MEMORY_HEAPS; ++i0) {
        yagl_unpack_VkMemoryHeap(&arg->memoryHeaps[i0], &packed_arg->memoryHeaps[i0]);
    }
}

static __inline void yagl_pack_VkPhysicalDeviceSparseProperties(packed_VkPhysicalDeviceSparseProperties *packed_arg, const VkPhysicalDeviceSparseProperties *arg)
{
    packed_arg->residencyStandard2DBlockShape = (VkBool32)arg->residencyStandard2DBlockShape;
    packed_arg->residencyStandard2DMultisampleBlockShape = (VkBool32)arg->residencyStandard2DMultisampleBlockShape;
    packed_arg->residencyStandard3DBlockShape = (VkBool32)arg->residencyStandard3DBlockShape;
    packed_arg->residencyAlignedMipSize = (VkBool32)arg->residencyAlignedMipSize;
    packed_arg->residencyNonResidentStrict = (VkBool32)arg->residencyNonResidentStrict;
}

static __inline void yagl_unpack_VkPhysicalDeviceSparseProperties(VkPhysicalDeviceSparseProperties *arg, const packed_VkPhysicalDeviceSparseProperties *packed_arg)
{
    arg->residencyStandard2DBlockShape = (VkBool32)packed_arg->residencyStandard2DBlockShape;
    arg->residencyStandard2DMultisampleBlockShape = (VkBool32)packed_arg->residencyStandard2DMultisampleBlockShape;
    arg->residencyStandard3DBlockShape = (VkBool32)packed_arg->residencyStandard3DBlockShape;
    arg->residencyAlignedMipSize = (VkBool32)packed_arg->residencyAlignedMipSize;
    arg->residencyNonResidentStrict = (VkBool32)packed_arg->residencyNonResidentStrict;
}

static __inline void yagl_pack_VkPhysicalDeviceProperties(packed_VkPhysicalDeviceProperties *packed_arg, const VkPhysicalDeviceProperties *arg)
{
    packed_arg->apiVersion = (uint32_t)arg->apiVersion;
    packed_arg->driverVersion = (uint32_t)arg->driverVersion;
    packed_arg->vendorID = (uint32_t)arg->vendorID;
    packed_arg->deviceID = (uint32_t)arg->deviceID;
    packed_arg->deviceType = (VkPhysicalDeviceType)arg->deviceType;
    memcpy(&packed_arg->deviceName[0], &arg->deviceName[0], sizeof(char) * VK_MAX_PHYSICAL_DEVICE_NAME_SIZE);
    memcpy(&packed_arg->pipelineCacheUUID[0], &arg->pipelineCacheUUID[0], sizeof(uint8_t) * VK_UUID_SIZE);
    yagl_pack_VkPhysicalDeviceLimits(&packed_arg->limits, &arg->limits);
    yagl_pack_VkPhysicalDeviceSparseProperties(&packed_arg->sparseProperties, &arg->sparseProperties);
}

static __inline void yagl_unpack_VkPhysicalDeviceProperties(VkPhysicalDeviceProperties *arg, const packed_VkPhysicalDeviceProperties *packed_arg)
{
    arg->apiVersion = (uint32_t)packed_arg->apiVersion;
    arg->driverVersion = (uint32_t)packed_arg->driverVersion;
    arg->vendorID = (uint32_t)packed_arg->vendorID;
    arg->deviceID = (uint32_t)packed_arg->deviceID;
    arg->deviceType = (VkPhysicalDeviceType)packed_arg->deviceType;
    memcpy(&arg->deviceName[0], &packed_arg->deviceName[0], sizeof(char) * VK_MAX_PHYSICAL_DEVICE_NAME_SIZE);
    memcpy(&arg->pipelineCacheUUID[0], &packed_arg->pipelineCacheUUID[0], sizeof(uint8_t) * VK_UUID_SIZE);
    yagl_unpack_VkPhysicalDeviceLimits(&arg->limits, &packed_arg->limits);
    yagl_unpack_VkPhysicalDeviceSparseProperties(&arg->sparseProperties, &packed_arg->sparseProperties);
}

static __inline void yagl_pack_VkPipelineColorBlendAttachmentState(packed_VkPipelineColorBlendAttachmentState *packed_arg, const VkPipelineColorBlendAttachmentState *arg)
{
    packed_arg->blendEnable = (VkBool32)arg->blendEnable;
    packed_arg->srcColorBlendFactor = (VkBlendFactor)arg->srcColorBlendFactor;
    packed_arg->dstColorBlendFactor = (VkBlendFactor)arg->dstColorBlendFactor;
    packed_arg->colorBlendOp = (VkBlendOp)arg->colorBlendOp;
    packed_arg->srcAlphaBlendFactor = (VkBlendFactor)arg->srcAlphaBlendFactor;
    packed_arg->dstAlphaBlendFactor = (VkBlendFactor)arg->dstAlphaBlendFactor;
    packed_arg->alphaBlendOp = (VkBlendOp)arg->alphaBlendOp;
    packed_arg->colorWriteMask = (VkColorComponentFlags)arg->colorWriteMask;
}

static __inline void yagl_unpack_VkPipelineColorBlendAttachmentState(VkPipelineColorBlendAttachmentState *arg, const packed_VkPipelineColorBlendAttachmentState *packed_arg)
{
    arg->blendEnable = (VkBool32)packed_arg->blendEnable;
    arg->srcColorBlendFactor = (VkBlendFactor)packed_arg->srcColorBlendFactor;
    arg->dstColorBlendFactor = (VkBlendFactor)packed_arg->dstColorBlendFactor;
    arg->colorBlendOp = (VkBlendOp)packed_arg->colorBlendOp;
    arg->srcAlphaBlendFactor = (VkBlendFactor)packed_arg->srcAlphaBlendFactor;
    arg->dstAlphaBlendFactor = (VkBlendFactor)packed_arg->dstAlphaBlendFactor;
    arg->alphaBlendOp = (VkBlendOp)packed_arg->alphaBlendOp;
    arg->colorWriteMask = (VkColorComponentFlags)packed_arg->colorWriteMask;
}

static __inline void yagl_pack_VkStencilOpState(packed_VkStencilOpState *packed_arg, const VkStencilOpState *arg)
{
    packed_arg->failOp = (VkStencilOp)arg->failOp;
    packed_arg->passOp = (VkStencilOp)arg->passOp;
    packed_arg->depthFailOp = (VkStencilOp)arg->depthFailOp;
    packed_arg->compareOp = (VkCompareOp)arg->compareOp;
    packed_arg->compareMask = (uint32_t)arg->compareMask;
    packed_arg->writeMask = (uint32_t)arg->writeMask;
    packed_arg->reference = (uint32_t)arg->reference;
}

static __inline void yagl_unpack_VkStencilOpState(VkStencilOpState *arg, const packed_VkStencilOpState *packed_arg)
{
    arg->failOp = (VkStencilOp)packed_arg->failOp;
    arg->passOp = (VkStencilOp)packed_arg->passOp;
    arg->depthFailOp = (VkStencilOp)packed_arg->depthFailOp;
    arg->compareOp = (VkCompareOp)packed_arg->compareOp;
    arg->compareMask = (uint32_t)packed_arg->compareMask;
    arg->writeMask = (uint32_t)packed_arg->writeMask;
    arg->reference = (uint32_t)packed_arg->reference;
}

static __inline void yagl_pack_VkPipelineDepthStencilStateCreateInfo(packed_VkPipelineDepthStencilStateCreateInfo *packed_arg, const VkPipelineDepthStencilStateCreateInfo *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->flags = (VkPipelineDepthStencilStateCreateFlags)arg->flags;
    packed_arg->depthTestEnable = (VkBool32)arg->depthTestEnable;
    packed_arg->depthWriteEnable = (VkBool32)arg->depthWriteEnable;
    packed_arg->depthCompareOp = (VkCompareOp)arg->depthCompareOp;
    packed_arg->depthBoundsTestEnable = (VkBool32)arg->depthBoundsTestEnable;
    packed_arg->stencilTestEnable = (VkBool32)arg->stencilTestEnable;
    yagl_pack_VkStencilOpState(&packed_arg->front, &arg->front);
    yagl_pack_VkStencilOpState(&packed_arg->back, &arg->back);
    packed_arg->minDepthBounds = (float)arg->minDepthBounds;
    packed_arg->maxDepthBounds = (float)arg->maxDepthBounds;
}

static __inline void yagl_unpack_VkPipelineDepthStencilStateCreateInfo(VkPipelineDepthStencilStateCreateInfo *arg, const packed_VkPipelineDepthStencilStateCreateInfo *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->flags = (VkPipelineDepthStencilStateCreateFlags)packed_arg->flags;
    arg->depthTestEnable = (VkBool32)packed_arg->depthTestEnable;
    arg->depthWriteEnable = (VkBool32)packed_arg->depthWriteEnable;
    arg->depthCompareOp = (VkCompareOp)packed_arg->depthCompareOp;
    arg->depthBoundsTestEnable = (VkBool32)packed_arg->depthBoundsTestEnable;
    arg->stencilTestEnable = (VkBool32)packed_arg->stencilTestEnable;
    yagl_unpack_VkStencilOpState(&arg->front, &packed_arg->front);
    yagl_unpack_VkStencilOpState(&arg->back, &packed_arg->back);
    arg->minDepthBounds = (float)packed_arg->minDepthBounds;
    arg->maxDepthBounds = (float)packed_arg->maxDepthBounds;
}

static __inline void yagl_pack_VkPipelineInputAssemblyStateCreateInfo(packed_VkPipelineInputAssemblyStateCreateInfo *packed_arg, const VkPipelineInputAssemblyStateCreateInfo *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->flags = (VkPipelineInputAssemblyStateCreateFlags)arg->flags;
    packed_arg->topology = (VkPrimitiveTopology)arg->topology;
    packed_arg->primitiveRestartEnable = (VkBool32)arg->primitiveRestartEnable;
}

static __inline void yagl_unpack_VkPipelineInputAssemblyStateCreateInfo(VkPipelineInputAssemblyStateCreateInfo *arg, const packed_VkPipelineInputAssemblyStateCreateInfo *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->flags = (VkPipelineInputAssemblyStateCreateFlags)packed_arg->flags;
    arg->topology = (VkPrimitiveTopology)packed_arg->topology;
    arg->primitiveRestartEnable = (VkBool32)packed_arg->primitiveRestartEnable;
}

static __inline void yagl_pack_VkPipelineRasterizationStateCreateInfo(packed_VkPipelineRasterizationStateCreateInfo *packed_arg, const VkPipelineRasterizationStateCreateInfo *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->flags = (VkPipelineRasterizationStateCreateFlags)arg->flags;
    packed_arg->depthClampEnable = (VkBool32)arg->depthClampEnable;
    packed_arg->rasterizerDiscardEnable = (VkBool32)arg->rasterizerDiscardEnable;
    packed_arg->polygonMode = (VkPolygonMode)arg->polygonMode;
    packed_arg->cullMode = (VkCullModeFlags)arg->cullMode;
    packed_arg->frontFace = (VkFrontFace)arg->frontFace;
    packed_arg->depthBiasEnable = (VkBool32)arg->depthBiasEnable;
    packed_arg->depthBiasConstantFactor = (float)arg->depthBiasConstantFactor;
    packed_arg->depthBiasClamp = (float)arg->depthBiasClamp;
    packed_arg->depthBiasSlopeFactor = (float)arg->depthBiasSlopeFactor;
    packed_arg->lineWidth = (float)arg->lineWidth;
}

static __inline void yagl_unpack_VkPipelineRasterizationStateCreateInfo(VkPipelineRasterizationStateCreateInfo *arg, const packed_VkPipelineRasterizationStateCreateInfo *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->flags = (VkPipelineRasterizationStateCreateFlags)packed_arg->flags;
    arg->depthClampEnable = (VkBool32)packed_arg->depthClampEnable;
    arg->rasterizerDiscardEnable = (VkBool32)packed_arg->rasterizerDiscardEnable;
    arg->polygonMode = (VkPolygonMode)packed_arg->polygonMode;
    arg->cullMode = (VkCullModeFlags)packed_arg->cullMode;
    arg->frontFace = (VkFrontFace)packed_arg->frontFace;
    arg->depthBiasEnable = (VkBool32)packed_arg->depthBiasEnable;
    arg->depthBiasConstantFactor = (float)packed_arg->depthBiasConstantFactor;
    arg->depthBiasClamp = (float)packed_arg->depthBiasClamp;
    arg->depthBiasSlopeFactor = (float)packed_arg->depthBiasSlopeFactor;
    arg->lineWidth = (float)packed_arg->lineWidth;
}

static __inline void yagl_pack_VkPipelineRasterizationStateRasterizationOrderAMD(packed_VkPipelineRasterizationStateRasterizationOrderAMD *packed_arg, const VkPipelineRasterizationStateRasterizationOrderAMD *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->rasterizationOrder = (VkRasterizationOrderAMD)arg->rasterizationOrder;
}

static __inline void yagl_unpack_VkPipelineRasterizationStateRasterizationOrderAMD(VkPipelineRasterizationStateRasterizationOrderAMD *arg, const packed_VkPipelineRasterizationStateRasterizationOrderAMD *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->rasterizationOrder = (VkRasterizationOrderAMD)packed_arg->rasterizationOrder;
}

static __inline void yagl_pack_VkPipelineTessellationStateCreateInfo(packed_VkPipelineTessellationStateCreateInfo *packed_arg, const VkPipelineTessellationStateCreateInfo *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->flags = (VkPipelineTessellationStateCreateFlags)arg->flags;
    packed_arg->patchControlPoints = (uint32_t)arg->patchControlPoints;
}

static __inline void yagl_unpack_VkPipelineTessellationStateCreateInfo(VkPipelineTessellationStateCreateInfo *arg, const packed_VkPipelineTessellationStateCreateInfo *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->flags = (VkPipelineTessellationStateCreateFlags)packed_arg->flags;
    arg->patchControlPoints = (uint32_t)packed_arg->patchControlPoints;
}

static __inline void yagl_pack_VkPushConstantRange(packed_VkPushConstantRange *packed_arg, const VkPushConstantRange *arg)
{
    packed_arg->stageFlags = (VkShaderStageFlags)arg->stageFlags;
    packed_arg->offset = (uint32_t)arg->offset;
    packed_arg->size = (uint32_t)arg->size;
}

static __inline void yagl_unpack_VkPushConstantRange(VkPushConstantRange *arg, const packed_VkPushConstantRange *packed_arg)
{
    arg->stageFlags = (VkShaderStageFlags)packed_arg->stageFlags;
    arg->offset = (uint32_t)packed_arg->offset;
    arg->size = (uint32_t)packed_arg->size;
}

static __inline void yagl_pack_VkQueryPoolCreateInfo(packed_VkQueryPoolCreateInfo *packed_arg, const VkQueryPoolCreateInfo *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->flags = (VkQueryPoolCreateFlags)arg->flags;
    packed_arg->queryType = (VkQueryType)arg->queryType;
    packed_arg->queryCount = (uint32_t)arg->queryCount;
    packed_arg->pipelineStatistics = (VkQueryPipelineStatisticFlags)arg->pipelineStatistics;
}

static __inline void yagl_unpack_VkQueryPoolCreateInfo(VkQueryPoolCreateInfo *arg, const packed_VkQueryPoolCreateInfo *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->flags = (VkQueryPoolCreateFlags)packed_arg->flags;
    arg->queryType = (VkQueryType)packed_arg->queryType;
    arg->queryCount = (uint32_t)packed_arg->queryCount;
    arg->pipelineStatistics = (VkQueryPipelineStatisticFlags)packed_arg->pipelineStatistics;
}

static __inline void yagl_pack_VkQueueFamilyProperties(packed_VkQueueFamilyProperties *packed_arg, const VkQueueFamilyProperties *arg)
{
    packed_arg->queueFlags = (VkQueueFlags)arg->queueFlags;
    packed_arg->queueCount = (uint32_t)arg->queueCount;
    packed_arg->timestampValidBits = (uint32_t)arg->timestampValidBits;
    yagl_pack_VkExtent3D(&packed_arg->minImageTransferGranularity, &arg->minImageTransferGranularity);
}

static __inline void yagl_unpack_VkQueueFamilyProperties(VkQueueFamilyProperties *arg, const packed_VkQueueFamilyProperties *packed_arg)
{
    arg->queueFlags = (VkQueueFlags)packed_arg->queueFlags;
    arg->queueCount = (uint32_t)packed_arg->queueCount;
    arg->timestampValidBits = (uint32_t)packed_arg->timestampValidBits;
    yagl_unpack_VkExtent3D(&arg->minImageTransferGranularity, &packed_arg->minImageTransferGranularity);
}

static __inline void yagl_pack_VkSamplerCreateInfo(packed_VkSamplerCreateInfo *packed_arg, const VkSamplerCreateInfo *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->flags = (VkSamplerCreateFlags)arg->flags;
    packed_arg->magFilter = (VkFilter)arg->magFilter;
    packed_arg->minFilter = (VkFilter)arg->minFilter;
    packed_arg->mipmapMode = (VkSamplerMipmapMode)arg->mipmapMode;
    packed_arg->addressModeU = (VkSamplerAddressMode)arg->addressModeU;
    packed_arg->addressModeV = (VkSamplerAddressMode)arg->addressModeV;
    packed_arg->addressModeW = (VkSamplerAddressMode)arg->addressModeW;
    packed_arg->mipLodBias = (float)arg->mipLodBias;
    packed_arg->anisotropyEnable = (VkBool32)arg->anisotropyEnable;
    packed_arg->maxAnisotropy = (float)arg->maxAnisotropy;
    packed_arg->compareEnable = (VkBool32)arg->compareEnable;
    packed_arg->compareOp = (VkCompareOp)arg->compareOp;
    packed_arg->minLod = (float)arg->minLod;
    packed_arg->maxLod = (float)arg->maxLod;
    packed_arg->borderColor = (VkBorderColor)arg->borderColor;
    packed_arg->unnormalizedCoordinates = (VkBool32)arg->unnormalizedCoordinates;
}

static __inline void yagl_unpack_VkSamplerCreateInfo(VkSamplerCreateInfo *arg, const packed_VkSamplerCreateInfo *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->flags = (VkSamplerCreateFlags)packed_arg->flags;
    arg->magFilter = (VkFilter)packed_arg->magFilter;
    arg->minFilter = (VkFilter)packed_arg->minFilter;
    arg->mipmapMode = (VkSamplerMipmapMode)packed_arg->mipmapMode;
    arg->addressModeU = (VkSamplerAddressMode)packed_arg->addressModeU;
    arg->addressModeV = (VkSamplerAddressMode)packed_arg->addressModeV;
    arg->addressModeW = (VkSamplerAddressMode)packed_arg->addressModeW;
    arg->mipLodBias = (float)packed_arg->mipLodBias;
    arg->anisotropyEnable = (VkBool32)packed_arg->anisotropyEnable;
    arg->maxAnisotropy = (float)packed_arg->maxAnisotropy;
    arg->compareEnable = (VkBool32)packed_arg->compareEnable;
    arg->compareOp = (VkCompareOp)packed_arg->compareOp;
    arg->minLod = (float)packed_arg->minLod;
    arg->maxLod = (float)packed_arg->maxLod;
    arg->borderColor = (VkBorderColor)packed_arg->borderColor;
    arg->unnormalizedCoordinates = (VkBool32)packed_arg->unnormalizedCoordinates;
}

static __inline void yagl_pack_VkSemaphoreCreateInfo(packed_VkSemaphoreCreateInfo *packed_arg, const VkSemaphoreCreateInfo *arg)
{
    packed_arg->sType = (VkStructureType)arg->sType;
    packed_arg->pNext = (uint64_t)(uintptr_t)arg->pNext;
    packed_arg->flags = (VkSemaphoreCreateFlags)arg->flags;
}

static __inline void yagl_unpack_VkSemaphoreCreateInfo(VkSemaphoreCreateInfo *arg, const packed_VkSemaphoreCreateInfo *packed_arg)
{
    arg->sType = (VkStructureType)packed_arg->sType;
    arg->pNext = (void *)(uintptr_t)packed_arg->pNext;
    arg->flags = (VkSemaphoreCreateFlags)packed_arg->flags;
}

static __inline void yagl_pack_VkSparseImageFormatProperties(packed_VkSparseImageFormatProperties *packed_arg, const VkSparseImageFormatProperties *arg)
{
    packed_arg->aspectMask = (VkImageAspectFlags)arg->aspectMask;
    yagl_pack_VkExtent3D(&packed_arg->imageGranularity, &arg->imageGranularity);
    packed_arg->flags = (VkSparseImageFormatFlags)arg->flags;
}

static __inline void yagl_unpack_VkSparseImageFormatProperties(VkSparseImageFormatProperties *arg, const packed_VkSparseImageFormatProperties *packed_arg)
{
    arg->aspectMask = (VkImageAspectFlags)packed_arg->aspectMask;
    yagl_unpack_VkExtent3D(&arg->imageGranularity, &packed_arg->imageGranularity);
    arg->flags = (VkSparseImageFormatFlags)packed_arg->flags;
}

static __inline void yagl_pack_VkSparseImageMemoryBind(packed_VkSparseImageMemoryBind *packed_arg, const VkSparseImageMemoryBind *arg)
{
    yagl_pack_VkImageSubresource(&packed_arg->subresource, &arg->subresource);
    yagl_pack_VkOffset3D(&packed_arg->offset, &arg->offset);
    yagl_pack_VkExtent3D(&packed_arg->extent, &arg->extent);
    packed_arg->memory = YAGL_VK_GET_GLOBAL_NAME(VkDeviceMemory, arg->memory);
    packed_arg->memoryOffset = (VkDeviceSize)arg->memoryOffset;
    packed_arg->flags = (VkSparseMemoryBindFlags)arg->flags;
}

static __inline void yagl_unpack_VkSparseImageMemoryBind(VkSparseImageMemoryBind *arg, const packed_VkSparseImageMemoryBind *packed_arg)
{
    yagl_unpack_VkImageSubresource(&arg->subresource, &packed_arg->subresource);
    yagl_unpack_VkOffset3D(&arg->offset, &packed_arg->offset);
    yagl_unpack_VkExtent3D(&arg->extent, &packed_arg->extent);
    arg->memory = YAGL_VK_GET_HANDLE_NODISP(VkDeviceMemory, packed_arg->memory);
    arg->memoryOffset = (VkDeviceSize)packed_arg->memoryOffset;
    arg->flags = (VkSparseMemoryBindFlags)packed_arg->flags;
}

static __inline void yagl_pack_VkSparseImageMemoryRequirements(packed_VkSparseImageMemoryRequirements *packed_arg, const VkSparseImageMemoryRequirements *arg)
{
    yagl_pack_VkSparseImageFormatProperties(&packed_arg->formatProperties, &arg->formatProperties);
    packed_arg->imageMipTailFirstLod = (uint32_t)arg->imageMipTailFirstLod;
    packed_arg->imageMipTailSize = (VkDeviceSize)arg->imageMipTailSize;
    packed_arg->imageMipTailOffset = (VkDeviceSize)arg->imageMipTailOffset;
    packed_arg->imageMipTailStride = (VkDeviceSize)arg->imageMipTailStride;
}

static __inline void yagl_unpack_VkSparseImageMemoryRequirements(VkSparseImageMemoryRequirements *arg, const packed_VkSparseImageMemoryRequirements *packed_arg)
{
    yagl_unpack_VkSparseImageFormatProperties(&arg->formatProperties, &packed_arg->formatProperties);
    arg->imageMipTailFirstLod = (uint32_t)packed_arg->imageMipTailFirstLod;
    arg->imageMipTailSize = (VkDeviceSize)packed_arg->imageMipTailSize;
    arg->imageMipTailOffset = (VkDeviceSize)packed_arg->imageMipTailOffset;
    arg->imageMipTailStride = (VkDeviceSize)packed_arg->imageMipTailStride;
}

static __inline void yagl_pack_VkSparseMemoryBind(packed_VkSparseMemoryBind *packed_arg, const VkSparseMemoryBind *arg)
{
    packed_arg->resourceOffset = (VkDeviceSize)arg->resourceOffset;
    packed_arg->size = (VkDeviceSize)arg->size;
    packed_arg->memory = YAGL_VK_GET_GLOBAL_NAME(VkDeviceMemory, arg->memory);
    packed_arg->memoryOffset = (VkDeviceSize)arg->memoryOffset;
    packed_arg->flags = (VkSparseMemoryBindFlags)arg->flags;
}

static __inline void yagl_unpack_VkSparseMemoryBind(VkSparseMemoryBind *arg, const packed_VkSparseMemoryBind *packed_arg)
{
    arg->resourceOffset = (VkDeviceSize)packed_arg->resourceOffset;
    arg->size = (VkDeviceSize)packed_arg->size;
    arg->memory = YAGL_VK_GET_HANDLE_NODISP(VkDeviceMemory, packed_arg->memory);
    arg->memoryOffset = (VkDeviceSize)packed_arg->memoryOffset;
    arg->flags = (VkSparseMemoryBindFlags)packed_arg->flags;
}

static __inline void yagl_pack_VkSpecializationMapEntry(packed_VkSpecializationMapEntry *packed_arg, const VkSpecializationMapEntry *arg)
{
    packed_arg->constantID = (uint32_t)arg->constantID;
    packed_arg->offset = (uint32_t)arg->offset;
    packed_arg->size = (uint64_t)arg->size;
}

static __inline void yagl_unpack_VkSpecializationMapEntry(VkSpecializationMapEntry *arg, const packed_VkSpecializationMapEntry *packed_arg)
{
    arg->constantID = (uint32_t)packed_arg->constantID;
    arg->offset = (uint32_t)packed_arg->offset;
    arg->size = (size_t)packed_arg->size;
}

static __inline void yagl_pack_VkSubpassDependency(packed_VkSubpassDependency *packed_arg, const VkSubpassDependency *arg)
{
    packed_arg->srcSubpass = (uint32_t)arg->srcSubpass;
    packed_arg->dstSubpass = (uint32_t)arg->dstSubpass;
    packed_arg->srcStageMask = (VkPipelineStageFlags)arg->srcStageMask;
    packed_arg->dstStageMask = (VkPipelineStageFlags)arg->dstStageMask;
    packed_arg->srcAccessMask = (VkAccessFlags)arg->srcAccessMask;
    packed_arg->dstAccessMask = (VkAccessFlags)arg->dstAccessMask;
    packed_arg->dependencyFlags = (VkDependencyFlags)arg->dependencyFlags;
}

static __inline void yagl_unpack_VkSubpassDependency(VkSubpassDependency *arg, const packed_VkSubpassDependency *packed_arg)
{
    arg->srcSubpass = (uint32_t)packed_arg->srcSubpass;
    arg->dstSubpass = (uint32_t)packed_arg->dstSubpass;
    arg->srcStageMask = (VkPipelineStageFlags)packed_arg->srcStageMask;
    arg->dstStageMask = (VkPipelineStageFlags)packed_arg->dstStageMask;
    arg->srcAccessMask = (VkAccessFlags)packed_arg->srcAccessMask;
    arg->dstAccessMask = (VkAccessFlags)packed_arg->dstAccessMask;
    arg->dependencyFlags = (VkDependencyFlags)packed_arg->dependencyFlags;
}

static __inline void yagl_pack_VkSubresourceLayout(packed_VkSubresourceLayout *packed_arg, const VkSubresourceLayout *arg)
{
    packed_arg->offset = (VkDeviceSize)arg->offset;
    packed_arg->size = (VkDeviceSize)arg->size;
    packed_arg->rowPitch = (VkDeviceSize)arg->rowPitch;
    packed_arg->arrayPitch = (VkDeviceSize)arg->arrayPitch;
    packed_arg->depthPitch = (VkDeviceSize)arg->depthPitch;
}

static __inline void yagl_unpack_VkSubresourceLayout(VkSubresourceLayout *arg, const packed_VkSubresourceLayout *packed_arg)
{
    arg->offset = (VkDeviceSize)packed_arg->offset;
    arg->size = (VkDeviceSize)packed_arg->size;
    arg->rowPitch = (VkDeviceSize)packed_arg->rowPitch;
    arg->arrayPitch = (VkDeviceSize)packed_arg->arrayPitch;
    arg->depthPitch = (VkDeviceSize)packed_arg->depthPitch;
}

static __inline void yagl_pack_VkSurfaceCapabilitiesKHR(packed_VkSurfaceCapabilitiesKHR *packed_arg, const VkSurfaceCapabilitiesKHR *arg)
{
    packed_arg->minImageCount = (uint32_t)arg->minImageCount;
    packed_arg->maxImageCount = (uint32_t)arg->maxImageCount;
    yagl_pack_VkExtent2D(&packed_arg->currentExtent, &arg->currentExtent);
    yagl_pack_VkExtent2D(&packed_arg->minImageExtent, &arg->minImageExtent);
    yagl_pack_VkExtent2D(&packed_arg->maxImageExtent, &arg->maxImageExtent);
    packed_arg->maxImageArrayLayers = (uint32_t)arg->maxImageArrayLayers;
    packed_arg->supportedTransforms = (VkSurfaceTransformFlagsKHR)arg->supportedTransforms;
    packed_arg->currentTransform = (VkSurfaceTransformFlagBitsKHR)arg->currentTransform;
    packed_arg->supportedCompositeAlpha = (VkCompositeAlphaFlagsKHR)arg->supportedCompositeAlpha;
    packed_arg->supportedUsageFlags = (VkImageUsageFlags)arg->supportedUsageFlags;
}

static __inline void yagl_unpack_VkSurfaceCapabilitiesKHR(VkSurfaceCapabilitiesKHR *arg, const packed_VkSurfaceCapabilitiesKHR *packed_arg)
{
    arg->minImageCount = (uint32_t)packed_arg->minImageCount;
    arg->maxImageCount = (uint32_t)packed_arg->maxImageCount;
    yagl_unpack_VkExtent2D(&arg->currentExtent, &packed_arg->currentExtent);
    yagl_unpack_VkExtent2D(&arg->minImageExtent, &packed_arg->minImageExtent);
    yagl_unpack_VkExtent2D(&arg->maxImageExtent, &packed_arg->maxImageExtent);
    arg->maxImageArrayLayers = (uint32_t)packed_arg->maxImageArrayLayers;
    arg->supportedTransforms = (VkSurfaceTransformFlagsKHR)packed_arg->supportedTransforms;
    arg->currentTransform = (VkSurfaceTransformFlagBitsKHR)packed_arg->currentTransform;
    arg->supportedCompositeAlpha = (VkCompositeAlphaFlagsKHR)packed_arg->supportedCompositeAlpha;
    arg->supportedUsageFlags = (VkImageUsageFlags)packed_arg->supportedUsageFlags;
}

static __inline void yagl_pack_VkSurfaceFormatKHR(packed_VkSurfaceFormatKHR *packed_arg, const VkSurfaceFormatKHR *arg)
{
    packed_arg->format = (VkFormat)arg->format;
    packed_arg->colorSpace = (VkColorSpaceKHR)arg->colorSpace;
}

static __inline void yagl_unpack_VkSurfaceFormatKHR(VkSurfaceFormatKHR *arg, const packed_VkSurfaceFormatKHR *packed_arg)
{
    arg->format = (VkFormat)packed_arg->format;
    arg->colorSpace = (VkColorSpaceKHR)packed_arg->colorSpace;
}

static __inline void yagl_pack_VkVertexInputAttributeDescription(packed_VkVertexInputAttributeDescription *packed_arg, const VkVertexInputAttributeDescription *arg)
{
    packed_arg->location = (uint32_t)arg->location;
    packed_arg->binding = (uint32_t)arg->binding;
    packed_arg->format = (VkFormat)arg->format;
    packed_arg->offset = (uint32_t)arg->offset;
}

static __inline void yagl_unpack_VkVertexInputAttributeDescription(VkVertexInputAttributeDescription *arg, const packed_VkVertexInputAttributeDescription *packed_arg)
{
    arg->location = (uint32_t)packed_arg->location;
    arg->binding = (uint32_t)packed_arg->binding;
    arg->format = (VkFormat)packed_arg->format;
    arg->offset = (uint32_t)packed_arg->offset;
}

static __inline void yagl_pack_VkVertexInputBindingDescription(packed_VkVertexInputBindingDescription *packed_arg, const VkVertexInputBindingDescription *arg)
{
    packed_arg->binding = (uint32_t)arg->binding;
    packed_arg->stride = (uint32_t)arg->stride;
    packed_arg->inputRate = (VkVertexInputRate)arg->inputRate;
}

static __inline void yagl_unpack_VkVertexInputBindingDescription(VkVertexInputBindingDescription *arg, const packed_VkVertexInputBindingDescription *packed_arg)
{
    arg->binding = (uint32_t)packed_arg->binding;
    arg->stride = (uint32_t)packed_arg->stride;
    arg->inputRate = (VkVertexInputRate)packed_arg->inputRate;
}

static __inline void yagl_pack_VkViewport(packed_VkViewport *packed_arg, const VkViewport *arg)
{
    packed_arg->x = (float)arg->x;
    packed_arg->y = (float)arg->y;
    packed_arg->width = (float)arg->width;
    packed_arg->height = (float)arg->height;
    packed_arg->minDepth = (float)arg->minDepth;
    packed_arg->maxDepth = (float)arg->maxDepth;
}

static __inline void yagl_unpack_VkViewport(VkViewport *arg, const packed_VkViewport *packed_arg)
{
    arg->x = (float)packed_arg->x;
    arg->y = (float)packed_arg->y;
    arg->width = (float)packed_arg->width;
    arg->height = (float)packed_arg->height;
    arg->minDepth = (float)packed_arg->minDepth;
    arg->maxDepth = (float)packed_arg->maxDepth;
}

#endif
