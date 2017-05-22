#include "vulkan/vulkan.h"
#include "yagl_transport.h"
#include "yagl_transport_vk.h"
#include "yagl_host_vk_calls.h"
#include "yagl_vk_calls.h"
#include "yagl_vk_packed_types.h"
#include "yagl_vk_pack_utils.h"

/*
 * vkGetPhysicalDeviceProperties, id = 0
 */

static void yagl_func_vkGetPhysicalDeviceProperties(struct yagl_transport *t)
{
    VkPhysicalDeviceProperties *pProperties;
    VkPhysicalDeviceProperties tmp_pProperties;
    packed_VkPhysicalDeviceProperties *packed_pProperties;
    pProperties = &tmp_pProperties;
    yagl_transport_get_in_struct(t, (void **) &packed_pProperties, sizeof(packed_VkPhysicalDeviceProperties));
    yagl_host_vkGetPhysicalDeviceProperties(pProperties);
    yagl_pack_VkPhysicalDeviceProperties(packed_pProperties, pProperties);
}

/*
 * vkGetPhysicalDeviceFeatures, id = 1
 */

static void yagl_func_vkGetPhysicalDeviceFeatures(struct yagl_transport *t)
{
    VkPhysicalDeviceFeatures *pFeatures;
    VkPhysicalDeviceFeatures tmp_pFeatures;
    packed_VkPhysicalDeviceFeatures *packed_pFeatures;
    pFeatures = &tmp_pFeatures;
    yagl_transport_get_in_struct(t, (void **) &packed_pFeatures, sizeof(packed_VkPhysicalDeviceFeatures));
    yagl_host_vkGetPhysicalDeviceFeatures(pFeatures);
    yagl_pack_VkPhysicalDeviceFeatures(packed_pFeatures, pFeatures);
}

/*
 * vkGetPhysicalDeviceFormatProperties, id = 2
 */

static void yagl_func_vkGetPhysicalDeviceFormatProperties(struct yagl_transport *t)
{
    VkFormat format;
    VkFormatProperties *pFormatProperties;
    VkFormatProperties tmp_pFormatProperties;
    packed_VkFormatProperties *packed_pFormatProperties;
    format = (VkFormat)yagl_transport_get_out_uint32_t(t);
    pFormatProperties = &tmp_pFormatProperties;
    yagl_transport_get_in_struct(t, (void **) &packed_pFormatProperties, sizeof(packed_VkFormatProperties));
    yagl_host_vkGetPhysicalDeviceFormatProperties(format, pFormatProperties);
    yagl_pack_VkFormatProperties(packed_pFormatProperties, pFormatProperties);
}

/*
 * vkGetPhysicalDeviceImageFormatProperties, id = 3
 */

static void yagl_func_vkGetPhysicalDeviceImageFormatProperties(struct yagl_transport *t)
{
    VkFormat format;
    VkImageType type;
    VkImageTiling tiling;
    VkImageUsageFlags usage;
    VkImageCreateFlags flags;
    VkImageFormatProperties *pImageFormatProperties;
    VkImageFormatProperties tmp_pImageFormatProperties;
    packed_VkImageFormatProperties *packed_pImageFormatProperties;
    VkResult *vkGetPhysicalDeviceImageFormatProperties_ret;

    format = (VkFormat)yagl_transport_get_out_uint32_t(t);
    type = (VkImageType)yagl_transport_get_out_uint32_t(t);
    tiling = (VkImageTiling)yagl_transport_get_out_uint32_t(t);
    usage = (VkImageUsageFlags)yagl_transport_get_out_uint32_t(t);
    flags = (VkImageCreateFlags)yagl_transport_get_out_uint32_t(t);
    pImageFormatProperties = &tmp_pImageFormatProperties;
    yagl_transport_get_in_struct(t, (void **) &packed_pImageFormatProperties, sizeof(packed_VkImageFormatProperties));
    yagl_transport_get_in_arg(t, (void **) &vkGetPhysicalDeviceImageFormatProperties_ret);
    *vkGetPhysicalDeviceImageFormatProperties_ret = yagl_host_vkGetPhysicalDeviceImageFormatProperties(format, type, tiling, usage, flags, pImageFormatProperties);
    yagl_pack_VkImageFormatProperties(packed_pImageFormatProperties, pImageFormatProperties);
}

/*
 * vkCmdBindPipeline, id = 4
 */

static void yagl_func_vkCmdBindPipeline(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkPipelineBindPoint pipelineBindPoint;
    VkPipeline pipeline;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    pipelineBindPoint = (VkPipelineBindPoint)yagl_transport_get_out_uint32_t(t);
    pipeline = YAGL_VK_GET_HANDLE_NODISP(VkPipeline, yagl_transport_get_out_vk_object(t));
    yagl_host_vkCmdBindPipeline(commandBuffer, pipelineBindPoint, pipeline);
}

/*
 * vkCmdSetViewport, id = 5
 */

static void yagl_func_vkCmdSetViewport(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    uint32_t firstViewport;
    uint32_t viewportCount;
    const VkViewport *pViewports;
    VkViewport *tmp_pViewports;
    packed_VkViewport *packed_pViewports;
    size_t i0 = 0;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    firstViewport = (uint32_t)yagl_transport_get_out_uint32_t(t);
    viewportCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pViewports = yagl_transport_get_tmp_buff(t, sizeof(VkViewport), viewportCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pViewports, sizeof(packed_VkViewport) * viewportCount);

    for (i0 = 0; i0 < viewportCount; ++i0) {
        yagl_unpack_VkViewport(&tmp_pViewports[i0], &packed_pViewports[i0]);
    }
    pViewports = (const VkViewport *)tmp_pViewports;
    yagl_host_vkCmdSetViewport(commandBuffer, firstViewport, viewportCount, pViewports);
}

/*
 * vkCmdSetScissor, id = 6
 */

static void yagl_func_vkCmdSetScissor(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    uint32_t firstScissor;
    uint32_t scissorCount;
    const VkRect2D *pScissors;
    VkRect2D *tmp_pScissors;
    packed_VkRect2D *packed_pScissors;
    size_t i0 = 0;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    firstScissor = (uint32_t)yagl_transport_get_out_uint32_t(t);
    scissorCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pScissors = yagl_transport_get_tmp_buff(t, sizeof(VkRect2D), scissorCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pScissors, sizeof(packed_VkRect2D) * scissorCount);

    for (i0 = 0; i0 < scissorCount; ++i0) {
        yagl_unpack_VkRect2D(&tmp_pScissors[i0], &packed_pScissors[i0]);
    }
    pScissors = (const VkRect2D *)tmp_pScissors;
    yagl_host_vkCmdSetScissor(commandBuffer, firstScissor, scissorCount, pScissors);
}

/*
 * vkCmdSetLineWidth, id = 7
 */

static void yagl_func_vkCmdSetLineWidth(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    float lineWidth;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    lineWidth = (float)yagl_transport_get_out_float(t);
    yagl_host_vkCmdSetLineWidth(commandBuffer, lineWidth);
}

/*
 * vkCmdSetDepthBias, id = 8
 */

static void yagl_func_vkCmdSetDepthBias(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    float depthBiasConstantFactor;
    float depthBiasClamp;
    float depthBiasSlopeFactor;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    depthBiasConstantFactor = (float)yagl_transport_get_out_float(t);
    depthBiasClamp = (float)yagl_transport_get_out_float(t);
    depthBiasSlopeFactor = (float)yagl_transport_get_out_float(t);
    yagl_host_vkCmdSetDepthBias(commandBuffer, depthBiasConstantFactor, depthBiasClamp, depthBiasSlopeFactor);
}

/*
 * vkCmdSetBlendConstants, id = 9
 */

static void yagl_func_vkCmdSetBlendConstants(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    float blendConstants[4];
    float *tmp_blendConstants;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    yagl_transport_get_out_array(t, sizeof(float), (const void **) &tmp_blendConstants, (int32_t *) NULL);
    memcpy(&blendConstants[0], tmp_blendConstants, sizeof(float) * 4);
    yagl_host_vkCmdSetBlendConstants(commandBuffer, blendConstants);
}

/*
 * vkCmdSetDepthBounds, id = 10
 */

static void yagl_func_vkCmdSetDepthBounds(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    float minDepthBounds;
    float maxDepthBounds;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    minDepthBounds = (float)yagl_transport_get_out_float(t);
    maxDepthBounds = (float)yagl_transport_get_out_float(t);
    yagl_host_vkCmdSetDepthBounds(commandBuffer, minDepthBounds, maxDepthBounds);
}

/*
 * vkCmdSetStencilCompareMask, id = 11
 */

static void yagl_func_vkCmdSetStencilCompareMask(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkStencilFaceFlags faceMask;
    uint32_t compareMask;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    faceMask = (VkStencilFaceFlags)yagl_transport_get_out_uint32_t(t);
    compareMask = (uint32_t)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdSetStencilCompareMask(commandBuffer, faceMask, compareMask);
}

/*
 * vkCmdSetStencilWriteMask, id = 12
 */

static void yagl_func_vkCmdSetStencilWriteMask(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkStencilFaceFlags faceMask;
    uint32_t writeMask;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    faceMask = (VkStencilFaceFlags)yagl_transport_get_out_uint32_t(t);
    writeMask = (uint32_t)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdSetStencilWriteMask(commandBuffer, faceMask, writeMask);
}

/*
 * vkCmdSetStencilReference, id = 13
 */

static void yagl_func_vkCmdSetStencilReference(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkStencilFaceFlags faceMask;
    uint32_t reference;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    faceMask = (VkStencilFaceFlags)yagl_transport_get_out_uint32_t(t);
    reference = (uint32_t)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdSetStencilReference(commandBuffer, faceMask, reference);
}

/*
 * vkCmdBindDescriptorSets, id = 14
 */

static void yagl_func_vkCmdBindDescriptorSets(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkPipelineBindPoint pipelineBindPoint;
    VkPipelineLayout layout;
    uint32_t firstSet;
    uint32_t descriptorSetCount;
    const VkDescriptorSet *pDescriptorSets;
    uint32_t dynamicOffsetCount;
    const uint32_t *pDynamicOffsets;
    VkDescriptorSet *tmp_pDescriptorSets;
    size_t i0 = 0;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    pipelineBindPoint = (VkPipelineBindPoint)yagl_transport_get_out_uint32_t(t);
    layout = YAGL_VK_GET_HANDLE_NODISP(VkPipelineLayout, yagl_transport_get_out_vk_object(t));
    firstSet = (uint32_t)yagl_transport_get_out_uint32_t(t);
    descriptorSetCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pDescriptorSets = yagl_transport_get_tmp_buff(t, sizeof(VkDescriptorSet), descriptorSetCount);

    for (i0 = 0; i0 < descriptorSetCount; ++i0) {
        tmp_pDescriptorSets[i0] = YAGL_VK_GET_HANDLE_NODISP(VkDescriptorSet, yagl_transport_get_out_vk_object(t));
    }
    pDescriptorSets = (VkDescriptorSet *) tmp_pDescriptorSets;
    dynamicOffsetCount = 0;
    yagl_transport_get_out_array(t, sizeof(uint32_t), (const void **) &pDynamicOffsets, (int32_t *) &dynamicOffsetCount);
    yagl_host_vkCmdBindDescriptorSets(commandBuffer, pipelineBindPoint, layout, firstSet, descriptorSetCount, pDescriptorSets, dynamicOffsetCount, pDynamicOffsets);
}

/*
 * vkCmdBindIndexBuffer, id = 15
 */

static void yagl_func_vkCmdBindIndexBuffer(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkBuffer buffer;
    VkDeviceSize offset;
    VkIndexType indexType;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    buffer = YAGL_VK_GET_HANDLE_NODISP(VkBuffer, yagl_transport_get_out_vk_object(t));
    offset = (VkDeviceSize)yagl_transport_get_out_uint64_t(t);
    indexType = (VkIndexType)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdBindIndexBuffer(commandBuffer, buffer, offset, indexType);
}

/*
 * vkCmdBindVertexBuffers, id = 16
 */

static void yagl_func_vkCmdBindVertexBuffers(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    uint32_t firstBinding;
    uint32_t bindingCount;
    const VkBuffer *pBuffers;
    const VkDeviceSize *pOffsets;
    VkBuffer *tmp_pBuffers;
    size_t i0 = 0;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    firstBinding = (uint32_t)yagl_transport_get_out_uint32_t(t);
    bindingCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pBuffers = yagl_transport_get_tmp_buff(t, sizeof(VkBuffer), bindingCount);

    for (i0 = 0; i0 < bindingCount; ++i0) {
        tmp_pBuffers[i0] = YAGL_VK_GET_HANDLE_NODISP(VkBuffer, yagl_transport_get_out_vk_object(t));
    }
    pBuffers = (VkBuffer *) tmp_pBuffers;
    yagl_transport_get_out_array(t, sizeof(VkDeviceSize), (const void **) &pOffsets, (int32_t *) &bindingCount);
    yagl_host_vkCmdBindVertexBuffers(commandBuffer, firstBinding, bindingCount, pBuffers, pOffsets);
}

/*
 * vkCmdDraw, id = 17
 */

static void yagl_func_vkCmdDraw(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    uint32_t vertexCount;
    uint32_t instanceCount;
    uint32_t firstVertex;
    uint32_t firstInstance;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    vertexCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    instanceCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    firstVertex = (uint32_t)yagl_transport_get_out_uint32_t(t);
    firstInstance = (uint32_t)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdDraw(commandBuffer, vertexCount, instanceCount, firstVertex, firstInstance);
}

/*
 * vkCmdDrawIndexed, id = 18
 */

static void yagl_func_vkCmdDrawIndexed(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    uint32_t indexCount;
    uint32_t instanceCount;
    uint32_t firstIndex;
    int32_t vertexOffset;
    uint32_t firstInstance;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    indexCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    instanceCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    firstIndex = (uint32_t)yagl_transport_get_out_uint32_t(t);
    vertexOffset = (int32_t)yagl_transport_get_out_uint32_t(t);
    firstInstance = (uint32_t)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdDrawIndexed(commandBuffer, indexCount, instanceCount, firstIndex, vertexOffset, firstInstance);
}

/*
 * vkCmdDrawIndirect, id = 19
 */

static void yagl_func_vkCmdDrawIndirect(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkBuffer buffer;
    VkDeviceSize offset;
    uint32_t drawCount;
    uint32_t stride;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    buffer = YAGL_VK_GET_HANDLE_NODISP(VkBuffer, yagl_transport_get_out_vk_object(t));
    offset = (VkDeviceSize)yagl_transport_get_out_uint64_t(t);
    drawCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    stride = (uint32_t)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdDrawIndirect(commandBuffer, buffer, offset, drawCount, stride);
}

/*
 * vkCmdDrawIndexedIndirect, id = 20
 */

static void yagl_func_vkCmdDrawIndexedIndirect(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkBuffer buffer;
    VkDeviceSize offset;
    uint32_t drawCount;
    uint32_t stride;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    buffer = YAGL_VK_GET_HANDLE_NODISP(VkBuffer, yagl_transport_get_out_vk_object(t));
    offset = (VkDeviceSize)yagl_transport_get_out_uint64_t(t);
    drawCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    stride = (uint32_t)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdDrawIndexedIndirect(commandBuffer, buffer, offset, drawCount, stride);
}

/*
 * vkCmdDispatch, id = 21
 */

static void yagl_func_vkCmdDispatch(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    uint32_t x;
    uint32_t y;
    uint32_t z;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    x = (uint32_t)yagl_transport_get_out_uint32_t(t);
    y = (uint32_t)yagl_transport_get_out_uint32_t(t);
    z = (uint32_t)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdDispatch(commandBuffer, x, y, z);
}

/*
 * vkCmdDispatchIndirect, id = 22
 */

static void yagl_func_vkCmdDispatchIndirect(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkBuffer buffer;
    VkDeviceSize offset;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    buffer = YAGL_VK_GET_HANDLE_NODISP(VkBuffer, yagl_transport_get_out_vk_object(t));
    offset = (VkDeviceSize)yagl_transport_get_out_uint64_t(t);
    yagl_host_vkCmdDispatchIndirect(commandBuffer, buffer, offset);
}

/*
 * vkCmdCopyBuffer, id = 23
 */

static void yagl_func_vkCmdCopyBuffer(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkBuffer srcBuffer;
    VkBuffer dstBuffer;
    uint32_t regionCount;
    const VkBufferCopy *pRegions;
    VkBufferCopy *tmp_pRegions;
    packed_VkBufferCopy *packed_pRegions;
    size_t i0 = 0;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    srcBuffer = YAGL_VK_GET_HANDLE_NODISP(VkBuffer, yagl_transport_get_out_vk_object(t));
    dstBuffer = YAGL_VK_GET_HANDLE_NODISP(VkBuffer, yagl_transport_get_out_vk_object(t));
    regionCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pRegions = yagl_transport_get_tmp_buff(t, sizeof(VkBufferCopy), regionCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pRegions, sizeof(packed_VkBufferCopy) * regionCount);

    for (i0 = 0; i0 < regionCount; ++i0) {
        yagl_unpack_VkBufferCopy(&tmp_pRegions[i0], &packed_pRegions[i0]);
    }
    pRegions = (const VkBufferCopy *)tmp_pRegions;
    yagl_host_vkCmdCopyBuffer(commandBuffer, srcBuffer, dstBuffer, regionCount, pRegions);
}

/*
 * vkCmdCopyImage, id = 24
 */

static void yagl_func_vkCmdCopyImage(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkImage srcImage;
    VkImageLayout srcImageLayout;
    VkImage dstImage;
    VkImageLayout dstImageLayout;
    uint32_t regionCount;
    const VkImageCopy *pRegions;
    VkImageCopy *tmp_pRegions;
    packed_VkImageCopy *packed_pRegions;
    size_t i0 = 0;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    srcImage = YAGL_VK_GET_HANDLE_NODISP(VkImage, yagl_transport_get_out_vk_object(t));
    srcImageLayout = (VkImageLayout)yagl_transport_get_out_uint32_t(t);
    dstImage = YAGL_VK_GET_HANDLE_NODISP(VkImage, yagl_transport_get_out_vk_object(t));
    dstImageLayout = (VkImageLayout)yagl_transport_get_out_uint32_t(t);
    regionCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pRegions = yagl_transport_get_tmp_buff(t, sizeof(VkImageCopy), regionCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pRegions, sizeof(packed_VkImageCopy) * regionCount);

    for (i0 = 0; i0 < regionCount; ++i0) {
        yagl_unpack_VkImageCopy(&tmp_pRegions[i0], &packed_pRegions[i0]);
    }
    pRegions = (const VkImageCopy *)tmp_pRegions;
    yagl_host_vkCmdCopyImage(commandBuffer, srcImage, srcImageLayout, dstImage, dstImageLayout, regionCount, pRegions);
}

/*
 * vkCmdBlitImage, id = 25
 */

static void yagl_func_vkCmdBlitImage(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkImage srcImage;
    VkImageLayout srcImageLayout;
    VkImage dstImage;
    VkImageLayout dstImageLayout;
    uint32_t regionCount;
    const VkImageBlit *pRegions;
    VkFilter filter;
    VkImageBlit *tmp_pRegions;
    packed_VkImageBlit *packed_pRegions;
    size_t i0 = 0;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    srcImage = YAGL_VK_GET_HANDLE_NODISP(VkImage, yagl_transport_get_out_vk_object(t));
    srcImageLayout = (VkImageLayout)yagl_transport_get_out_uint32_t(t);
    dstImage = YAGL_VK_GET_HANDLE_NODISP(VkImage, yagl_transport_get_out_vk_object(t));
    dstImageLayout = (VkImageLayout)yagl_transport_get_out_uint32_t(t);
    regionCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pRegions = yagl_transport_get_tmp_buff(t, sizeof(VkImageBlit), regionCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pRegions, sizeof(packed_VkImageBlit) * regionCount);

    for (i0 = 0; i0 < regionCount; ++i0) {
        yagl_unpack_VkImageBlit(&tmp_pRegions[i0], &packed_pRegions[i0]);
    }
    pRegions = (const VkImageBlit *)tmp_pRegions;
    filter = (VkFilter)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdBlitImage(commandBuffer, srcImage, srcImageLayout, dstImage, dstImageLayout, regionCount, pRegions, filter);
}

/*
 * vkCmdCopyBufferToImage, id = 26
 */

static void yagl_func_vkCmdCopyBufferToImage(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkBuffer srcBuffer;
    VkImage dstImage;
    VkImageLayout dstImageLayout;
    uint32_t regionCount;
    const VkBufferImageCopy *pRegions;
    VkBufferImageCopy *tmp_pRegions;
    packed_VkBufferImageCopy *packed_pRegions;
    size_t i0 = 0;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    srcBuffer = YAGL_VK_GET_HANDLE_NODISP(VkBuffer, yagl_transport_get_out_vk_object(t));
    dstImage = YAGL_VK_GET_HANDLE_NODISP(VkImage, yagl_transport_get_out_vk_object(t));
    dstImageLayout = (VkImageLayout)yagl_transport_get_out_uint32_t(t);
    regionCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pRegions = yagl_transport_get_tmp_buff(t, sizeof(VkBufferImageCopy), regionCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pRegions, sizeof(packed_VkBufferImageCopy) * regionCount);

    for (i0 = 0; i0 < regionCount; ++i0) {
        yagl_unpack_VkBufferImageCopy(&tmp_pRegions[i0], &packed_pRegions[i0]);
    }
    pRegions = (const VkBufferImageCopy *)tmp_pRegions;
    yagl_host_vkCmdCopyBufferToImage(commandBuffer, srcBuffer, dstImage, dstImageLayout, regionCount, pRegions);
}

/*
 * vkCmdCopyImageToBuffer, id = 27
 */

static void yagl_func_vkCmdCopyImageToBuffer(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkImage srcImage;
    VkImageLayout srcImageLayout;
    VkBuffer dstBuffer;
    uint32_t regionCount;
    const VkBufferImageCopy *pRegions;
    VkBufferImageCopy *tmp_pRegions;
    packed_VkBufferImageCopy *packed_pRegions;
    size_t i0 = 0;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    srcImage = YAGL_VK_GET_HANDLE_NODISP(VkImage, yagl_transport_get_out_vk_object(t));
    srcImageLayout = (VkImageLayout)yagl_transport_get_out_uint32_t(t);
    dstBuffer = YAGL_VK_GET_HANDLE_NODISP(VkBuffer, yagl_transport_get_out_vk_object(t));
    regionCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pRegions = yagl_transport_get_tmp_buff(t, sizeof(VkBufferImageCopy), regionCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pRegions, sizeof(packed_VkBufferImageCopy) * regionCount);

    for (i0 = 0; i0 < regionCount; ++i0) {
        yagl_unpack_VkBufferImageCopy(&tmp_pRegions[i0], &packed_pRegions[i0]);
    }
    pRegions = (const VkBufferImageCopy *)tmp_pRegions;
    yagl_host_vkCmdCopyImageToBuffer(commandBuffer, srcImage, srcImageLayout, dstBuffer, regionCount, pRegions);
}

/*
 * vkCmdUpdateBuffer, id = 28
 */

static void yagl_func_vkCmdUpdateBuffer(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkBuffer dstBuffer;
    VkDeviceSize dstOffset;
    VkDeviceSize dataSize;
    const void *pData;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    dstBuffer = YAGL_VK_GET_HANDLE_NODISP(VkBuffer, yagl_transport_get_out_vk_object(t));
    dstOffset = (VkDeviceSize)yagl_transport_get_out_uint64_t(t);
    dataSize = 0;
    yagl_transport_get_out_array(t, 1, (const void **) &pData, (int32_t *) &dataSize);
    yagl_host_vkCmdUpdateBuffer(commandBuffer, dstBuffer, dstOffset, dataSize, pData);
}

/*
 * vkCmdFillBuffer, id = 29
 */

static void yagl_func_vkCmdFillBuffer(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkBuffer dstBuffer;
    VkDeviceSize dstOffset;
    VkDeviceSize size;
    uint32_t data;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    dstBuffer = YAGL_VK_GET_HANDLE_NODISP(VkBuffer, yagl_transport_get_out_vk_object(t));
    dstOffset = (VkDeviceSize)yagl_transport_get_out_uint64_t(t);
    size = (VkDeviceSize)yagl_transport_get_out_uint64_t(t);
    data = (uint32_t)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdFillBuffer(commandBuffer, dstBuffer, dstOffset, size, data);
}

/*
 * vkCmdClearColorImage, id = 30
 */

static void yagl_func_vkCmdClearColorImage(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkImage image;
    VkImageLayout imageLayout;
    const VkClearColorValue *pColor;
    uint32_t rangeCount;
    const VkImageSubresourceRange *pRanges;
    VkClearColorValue *tmp_pColor;
    VkImageSubresourceRange *tmp_pRanges;
    packed_VkClearColorValue *packed_pColor;
    packed_VkImageSubresourceRange *packed_pRanges;
    size_t i0 = 0;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    image = YAGL_VK_GET_HANDLE_NODISP(VkImage, yagl_transport_get_out_vk_object(t));
    imageLayout = (VkImageLayout)yagl_transport_get_out_uint32_t(t);
    tmp_pColor = yagl_transport_get_tmp_buff(t, sizeof(VkClearColorValue), 1);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pColor, sizeof(packed_VkClearColorValue) * 1);
    yagl_unpack_VkClearColorValue(tmp_pColor, packed_pColor);
    pColor = (const VkClearColorValue *)tmp_pColor;
    rangeCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pRanges = yagl_transport_get_tmp_buff(t, sizeof(VkImageSubresourceRange), rangeCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pRanges, sizeof(packed_VkImageSubresourceRange) * rangeCount);

    for (i0 = 0; i0 < rangeCount; ++i0) {
        yagl_unpack_VkImageSubresourceRange(&tmp_pRanges[i0], &packed_pRanges[i0]);
    }
    pRanges = (const VkImageSubresourceRange *)tmp_pRanges;
    yagl_host_vkCmdClearColorImage(commandBuffer, image, imageLayout, pColor, rangeCount, pRanges);
}

/*
 * vkCmdClearDepthStencilImage, id = 31
 */

static void yagl_func_vkCmdClearDepthStencilImage(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkImage image;
    VkImageLayout imageLayout;
    const VkClearDepthStencilValue *pDepthStencil;
    uint32_t rangeCount;
    const VkImageSubresourceRange *pRanges;
    VkClearDepthStencilValue *tmp_pDepthStencil;
    VkImageSubresourceRange *tmp_pRanges;
    packed_VkClearDepthStencilValue *packed_pDepthStencil;
    packed_VkImageSubresourceRange *packed_pRanges;
    size_t i0 = 0;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    image = YAGL_VK_GET_HANDLE_NODISP(VkImage, yagl_transport_get_out_vk_object(t));
    imageLayout = (VkImageLayout)yagl_transport_get_out_uint32_t(t);
    tmp_pDepthStencil = yagl_transport_get_tmp_buff(t, sizeof(VkClearDepthStencilValue), 1);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pDepthStencil, sizeof(packed_VkClearDepthStencilValue) * 1);
    yagl_unpack_VkClearDepthStencilValue(tmp_pDepthStencil, packed_pDepthStencil);
    pDepthStencil = (const VkClearDepthStencilValue *)tmp_pDepthStencil;
    rangeCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pRanges = yagl_transport_get_tmp_buff(t, sizeof(VkImageSubresourceRange), rangeCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pRanges, sizeof(packed_VkImageSubresourceRange) * rangeCount);

    for (i0 = 0; i0 < rangeCount; ++i0) {
        yagl_unpack_VkImageSubresourceRange(&tmp_pRanges[i0], &packed_pRanges[i0]);
    }
    pRanges = (const VkImageSubresourceRange *)tmp_pRanges;
    yagl_host_vkCmdClearDepthStencilImage(commandBuffer, image, imageLayout, pDepthStencil, rangeCount, pRanges);
}

/*
 * vkCmdClearAttachments, id = 32
 */

static void yagl_func_vkCmdClearAttachments(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    uint32_t attachmentCount;
    const VkClearAttachment *pAttachments;
    uint32_t rectCount;
    const VkClearRect *pRects;
    VkClearAttachment *tmp_pAttachments;
    VkClearRect *tmp_pRects;
    packed_VkClearAttachment *packed_pAttachments;
    packed_VkClearRect *packed_pRects;
    size_t i0 = 0;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    attachmentCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pAttachments = yagl_transport_get_tmp_buff(t, sizeof(VkClearAttachment), attachmentCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pAttachments, sizeof(packed_VkClearAttachment) * attachmentCount);

    for (i0 = 0; i0 < attachmentCount; ++i0) {
        yagl_unpack_VkClearAttachment(&tmp_pAttachments[i0], &packed_pAttachments[i0]);
    }
    pAttachments = (const VkClearAttachment *)tmp_pAttachments;
    rectCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pRects = yagl_transport_get_tmp_buff(t, sizeof(VkClearRect), rectCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pRects, sizeof(packed_VkClearRect) * rectCount);

    for (i0 = 0; i0 < rectCount; ++i0) {
        yagl_unpack_VkClearRect(&tmp_pRects[i0], &packed_pRects[i0]);
    }
    pRects = (const VkClearRect *)tmp_pRects;
    yagl_host_vkCmdClearAttachments(commandBuffer, attachmentCount, pAttachments, rectCount, pRects);
}

/*
 * vkCmdResolveImage, id = 33
 */

static void yagl_func_vkCmdResolveImage(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkImage srcImage;
    VkImageLayout srcImageLayout;
    VkImage dstImage;
    VkImageLayout dstImageLayout;
    uint32_t regionCount;
    const VkImageResolve *pRegions;
    VkImageResolve *tmp_pRegions;
    packed_VkImageResolve *packed_pRegions;
    size_t i0 = 0;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    srcImage = YAGL_VK_GET_HANDLE_NODISP(VkImage, yagl_transport_get_out_vk_object(t));
    srcImageLayout = (VkImageLayout)yagl_transport_get_out_uint32_t(t);
    dstImage = YAGL_VK_GET_HANDLE_NODISP(VkImage, yagl_transport_get_out_vk_object(t));
    dstImageLayout = (VkImageLayout)yagl_transport_get_out_uint32_t(t);
    regionCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pRegions = yagl_transport_get_tmp_buff(t, sizeof(VkImageResolve), regionCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pRegions, sizeof(packed_VkImageResolve) * regionCount);

    for (i0 = 0; i0 < regionCount; ++i0) {
        yagl_unpack_VkImageResolve(&tmp_pRegions[i0], &packed_pRegions[i0]);
    }
    pRegions = (const VkImageResolve *)tmp_pRegions;
    yagl_host_vkCmdResolveImage(commandBuffer, srcImage, srcImageLayout, dstImage, dstImageLayout, regionCount, pRegions);
}

/*
 * vkCmdSetEvent, id = 34
 */

static void yagl_func_vkCmdSetEvent(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkEvent event;
    VkPipelineStageFlags stageMask;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    event = YAGL_VK_GET_HANDLE_NODISP(VkEvent, yagl_transport_get_out_vk_object(t));
    stageMask = (VkPipelineStageFlags)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdSetEvent(commandBuffer, event, stageMask);
}

/*
 * vkCmdResetEvent, id = 35
 */

static void yagl_func_vkCmdResetEvent(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkEvent event;
    VkPipelineStageFlags stageMask;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    event = YAGL_VK_GET_HANDLE_NODISP(VkEvent, yagl_transport_get_out_vk_object(t));
    stageMask = (VkPipelineStageFlags)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdResetEvent(commandBuffer, event, stageMask);
}

/*
 * vkCmdWaitEvents, id = 36
 */

static void yagl_func_vkCmdWaitEvents(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    uint32_t eventCount;
    const VkEvent *pEvents;
    VkPipelineStageFlags srcStageMask;
    VkPipelineStageFlags dstStageMask;
    uint32_t memoryBarrierCount;
    const VkMemoryBarrier *pMemoryBarriers;
    uint32_t bufferMemoryBarrierCount;
    const VkBufferMemoryBarrier *pBufferMemoryBarriers;
    uint32_t imageMemoryBarrierCount;
    const VkImageMemoryBarrier *pImageMemoryBarriers;
    VkEvent *tmp_pEvents;
    VkMemoryBarrier *tmp_pMemoryBarriers;
    VkBufferMemoryBarrier *tmp_pBufferMemoryBarriers;
    VkImageMemoryBarrier *tmp_pImageMemoryBarriers;
    packed_VkMemoryBarrier *packed_pMemoryBarriers;
    packed_VkBufferMemoryBarrier *packed_pBufferMemoryBarriers;
    packed_VkImageMemoryBarrier *packed_pImageMemoryBarriers;
    size_t i0 = 0;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    eventCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pEvents = yagl_transport_get_tmp_buff(t, sizeof(VkEvent), eventCount);

    for (i0 = 0; i0 < eventCount; ++i0) {
        tmp_pEvents[i0] = YAGL_VK_GET_HANDLE_NODISP(VkEvent, yagl_transport_get_out_vk_object(t));
    }
    pEvents = (VkEvent *) tmp_pEvents;
    srcStageMask = (VkPipelineStageFlags)yagl_transport_get_out_uint32_t(t);
    dstStageMask = (VkPipelineStageFlags)yagl_transport_get_out_uint32_t(t);
    memoryBarrierCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pMemoryBarriers = yagl_transport_get_tmp_buff(t, sizeof(VkMemoryBarrier), memoryBarrierCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pMemoryBarriers, sizeof(packed_VkMemoryBarrier) * memoryBarrierCount);

    for (i0 = 0; i0 < memoryBarrierCount; ++i0) {
        yagl_unpack_VkMemoryBarrier(&tmp_pMemoryBarriers[i0], &packed_pMemoryBarriers[i0]);
    }
    pMemoryBarriers = (const VkMemoryBarrier *)tmp_pMemoryBarriers;
    bufferMemoryBarrierCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pBufferMemoryBarriers = yagl_transport_get_tmp_buff(t, sizeof(VkBufferMemoryBarrier), bufferMemoryBarrierCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pBufferMemoryBarriers, sizeof(packed_VkBufferMemoryBarrier) * bufferMemoryBarrierCount);

    for (i0 = 0; i0 < bufferMemoryBarrierCount; ++i0) {
        yagl_unpack_VkBufferMemoryBarrier(&tmp_pBufferMemoryBarriers[i0], &packed_pBufferMemoryBarriers[i0]);
    }
    pBufferMemoryBarriers = (const VkBufferMemoryBarrier *)tmp_pBufferMemoryBarriers;
    imageMemoryBarrierCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pImageMemoryBarriers = yagl_transport_get_tmp_buff(t, sizeof(VkImageMemoryBarrier), imageMemoryBarrierCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pImageMemoryBarriers, sizeof(packed_VkImageMemoryBarrier) * imageMemoryBarrierCount);

    for (i0 = 0; i0 < imageMemoryBarrierCount; ++i0) {
        yagl_unpack_VkImageMemoryBarrier(&tmp_pImageMemoryBarriers[i0], &packed_pImageMemoryBarriers[i0]);
    }
    pImageMemoryBarriers = (const VkImageMemoryBarrier *)tmp_pImageMemoryBarriers;
    yagl_host_vkCmdWaitEvents(commandBuffer, eventCount, pEvents, srcStageMask, dstStageMask, memoryBarrierCount, pMemoryBarriers, bufferMemoryBarrierCount, pBufferMemoryBarriers, imageMemoryBarrierCount, pImageMemoryBarriers);
}

/*
 * vkCmdPipelineBarrier, id = 37
 */

static void yagl_func_vkCmdPipelineBarrier(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkPipelineStageFlags srcStageMask;
    VkPipelineStageFlags dstStageMask;
    VkDependencyFlags dependencyFlags;
    uint32_t memoryBarrierCount;
    const VkMemoryBarrier *pMemoryBarriers;
    uint32_t bufferMemoryBarrierCount;
    const VkBufferMemoryBarrier *pBufferMemoryBarriers;
    uint32_t imageMemoryBarrierCount;
    const VkImageMemoryBarrier *pImageMemoryBarriers;
    VkMemoryBarrier *tmp_pMemoryBarriers;
    VkBufferMemoryBarrier *tmp_pBufferMemoryBarriers;
    VkImageMemoryBarrier *tmp_pImageMemoryBarriers;
    packed_VkMemoryBarrier *packed_pMemoryBarriers;
    packed_VkBufferMemoryBarrier *packed_pBufferMemoryBarriers;
    packed_VkImageMemoryBarrier *packed_pImageMemoryBarriers;
    size_t i0 = 0;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    srcStageMask = (VkPipelineStageFlags)yagl_transport_get_out_uint32_t(t);
    dstStageMask = (VkPipelineStageFlags)yagl_transport_get_out_uint32_t(t);
    dependencyFlags = (VkDependencyFlags)yagl_transport_get_out_uint32_t(t);
    memoryBarrierCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pMemoryBarriers = yagl_transport_get_tmp_buff(t, sizeof(VkMemoryBarrier), memoryBarrierCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pMemoryBarriers, sizeof(packed_VkMemoryBarrier) * memoryBarrierCount);

    for (i0 = 0; i0 < memoryBarrierCount; ++i0) {
        yagl_unpack_VkMemoryBarrier(&tmp_pMemoryBarriers[i0], &packed_pMemoryBarriers[i0]);
    }
    pMemoryBarriers = (const VkMemoryBarrier *)tmp_pMemoryBarriers;
    bufferMemoryBarrierCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pBufferMemoryBarriers = yagl_transport_get_tmp_buff(t, sizeof(VkBufferMemoryBarrier), bufferMemoryBarrierCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pBufferMemoryBarriers, sizeof(packed_VkBufferMemoryBarrier) * bufferMemoryBarrierCount);

    for (i0 = 0; i0 < bufferMemoryBarrierCount; ++i0) {
        yagl_unpack_VkBufferMemoryBarrier(&tmp_pBufferMemoryBarriers[i0], &packed_pBufferMemoryBarriers[i0]);
    }
    pBufferMemoryBarriers = (const VkBufferMemoryBarrier *)tmp_pBufferMemoryBarriers;
    imageMemoryBarrierCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pImageMemoryBarriers = yagl_transport_get_tmp_buff(t, sizeof(VkImageMemoryBarrier), imageMemoryBarrierCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pImageMemoryBarriers, sizeof(packed_VkImageMemoryBarrier) * imageMemoryBarrierCount);

    for (i0 = 0; i0 < imageMemoryBarrierCount; ++i0) {
        yagl_unpack_VkImageMemoryBarrier(&tmp_pImageMemoryBarriers[i0], &packed_pImageMemoryBarriers[i0]);
    }
    pImageMemoryBarriers = (const VkImageMemoryBarrier *)tmp_pImageMemoryBarriers;
    yagl_host_vkCmdPipelineBarrier(commandBuffer, srcStageMask, dstStageMask, dependencyFlags, memoryBarrierCount, pMemoryBarriers, bufferMemoryBarrierCount, pBufferMemoryBarriers, imageMemoryBarrierCount, pImageMemoryBarriers);
}

/*
 * vkCmdBeginQuery, id = 38
 */

static void yagl_func_vkCmdBeginQuery(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkQueryPool queryPool;
    uint32_t query;
    VkQueryControlFlags flags;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    queryPool = YAGL_VK_GET_HANDLE_NODISP(VkQueryPool, yagl_transport_get_out_vk_object(t));
    query = (uint32_t)yagl_transport_get_out_uint32_t(t);
    flags = (VkQueryControlFlags)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdBeginQuery(commandBuffer, queryPool, query, flags);
}

/*
 * vkCmdEndQuery, id = 39
 */

static void yagl_func_vkCmdEndQuery(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkQueryPool queryPool;
    uint32_t query;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    queryPool = YAGL_VK_GET_HANDLE_NODISP(VkQueryPool, yagl_transport_get_out_vk_object(t));
    query = (uint32_t)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdEndQuery(commandBuffer, queryPool, query);
}

/*
 * vkCmdResetQueryPool, id = 40
 */

static void yagl_func_vkCmdResetQueryPool(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkQueryPool queryPool;
    uint32_t firstQuery;
    uint32_t queryCount;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    queryPool = YAGL_VK_GET_HANDLE_NODISP(VkQueryPool, yagl_transport_get_out_vk_object(t));
    firstQuery = (uint32_t)yagl_transport_get_out_uint32_t(t);
    queryCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdResetQueryPool(commandBuffer, queryPool, firstQuery, queryCount);
}

/*
 * vkCmdWriteTimestamp, id = 41
 */

static void yagl_func_vkCmdWriteTimestamp(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkPipelineStageFlagBits pipelineStage;
    VkQueryPool queryPool;
    uint32_t query;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    pipelineStage = (VkPipelineStageFlagBits)yagl_transport_get_out_uint32_t(t);
    queryPool = YAGL_VK_GET_HANDLE_NODISP(VkQueryPool, yagl_transport_get_out_vk_object(t));
    query = (uint32_t)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdWriteTimestamp(commandBuffer, pipelineStage, queryPool, query);
}

/*
 * vkCmdCopyQueryPoolResults, id = 42
 */

static void yagl_func_vkCmdCopyQueryPoolResults(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkQueryPool queryPool;
    uint32_t firstQuery;
    uint32_t queryCount;
    VkBuffer dstBuffer;
    VkDeviceSize dstOffset;
    VkDeviceSize stride;
    VkQueryResultFlags flags;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    queryPool = YAGL_VK_GET_HANDLE_NODISP(VkQueryPool, yagl_transport_get_out_vk_object(t));
    firstQuery = (uint32_t)yagl_transport_get_out_uint32_t(t);
    queryCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    dstBuffer = YAGL_VK_GET_HANDLE_NODISP(VkBuffer, yagl_transport_get_out_vk_object(t));
    dstOffset = (VkDeviceSize)yagl_transport_get_out_uint64_t(t);
    stride = (VkDeviceSize)yagl_transport_get_out_uint64_t(t);
    flags = (VkQueryResultFlags)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdCopyQueryPoolResults(commandBuffer, queryPool, firstQuery, queryCount, dstBuffer, dstOffset, stride, flags);
}

/*
 * vkCmdPushConstants, id = 43
 */

static void yagl_func_vkCmdPushConstants(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkPipelineLayout layout;
    VkShaderStageFlags stageFlags;
    uint32_t offset;
    uint32_t size;
    const void *pValues;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    layout = YAGL_VK_GET_HANDLE_NODISP(VkPipelineLayout, yagl_transport_get_out_vk_object(t));
    stageFlags = (VkShaderStageFlags)yagl_transport_get_out_uint32_t(t);
    offset = (uint32_t)yagl_transport_get_out_uint32_t(t);
    size = 0;
    yagl_transport_get_out_array(t, 1, (const void **) &pValues, (int32_t *) &size);
    yagl_host_vkCmdPushConstants(commandBuffer, layout, stageFlags, offset, size, pValues);
}

/*
 * vkCmdBeginRenderPass, id = 44
 */

static void yagl_func_vkCmdBeginRenderPass(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    const VkRenderPassBeginInfo *pRenderPassBegin;
    VkSubpassContents contents;
    VkRenderPassBeginInfo *tmp_pRenderPassBegin;
    VkClearValue *tmp_pRenderPassBegin_pClearValues;
    packed_VkRect2D *packed_pRenderPassBegin_renderArea;
    packed_VkClearValue *packed_pRenderPassBegin_pClearValues;
    size_t i0 = 0;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    tmp_pRenderPassBegin = yagl_transport_get_tmp_buff(t, sizeof(VkRenderPassBeginInfo), 1);
    tmp_pRenderPassBegin->sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    tmp_pRenderPassBegin->pNext = NULL;
    tmp_pRenderPassBegin->renderPass = YAGL_VK_GET_HANDLE_NODISP(VkRenderPass, yagl_transport_get_out_vk_object(t));
    tmp_pRenderPassBegin->framebuffer = YAGL_VK_GET_HANDLE_NODISP(VkFramebuffer, yagl_transport_get_out_vk_object(t));
    yagl_transport_get_out_reserved(t, (const void **)&packed_pRenderPassBegin_renderArea, sizeof(packed_VkRect2D) * 1);
    yagl_unpack_VkRect2D(&tmp_pRenderPassBegin->renderArea, packed_pRenderPassBegin_renderArea);
    tmp_pRenderPassBegin->clearValueCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    if (yagl_transport_get_out_uintptr_t(t)) {
        tmp_pRenderPassBegin_pClearValues = yagl_transport_get_tmp_buff(t, sizeof(VkClearValue), tmp_pRenderPassBegin->clearValueCount);
        yagl_transport_get_out_reserved(t, (const void **)&packed_pRenderPassBegin_pClearValues, sizeof(packed_VkClearValue) * tmp_pRenderPassBegin->clearValueCount);

        for (i0 = 0; i0 < tmp_pRenderPassBegin->clearValueCount; ++i0) {
            yagl_unpack_VkClearValue(&tmp_pRenderPassBegin_pClearValues[i0], &packed_pRenderPassBegin_pClearValues[i0]);
        }
        tmp_pRenderPassBegin->pClearValues = (const VkClearValue *)tmp_pRenderPassBegin_pClearValues;
    } else {
        tmp_pRenderPassBegin->pClearValues = NULL;
    }
    pRenderPassBegin = tmp_pRenderPassBegin;
    contents = (VkSubpassContents)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdBeginRenderPass(commandBuffer, pRenderPassBegin, contents);
}

/*
 * vkCmdNextSubpass, id = 45
 */

static void yagl_func_vkCmdNextSubpass(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkSubpassContents contents;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    contents = (VkSubpassContents)yagl_transport_get_out_uint32_t(t);
    yagl_host_vkCmdNextSubpass(commandBuffer, contents);
}

/*
 * vkCmdEndRenderPass, id = 46
 */

static void yagl_func_vkCmdEndRenderPass(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    yagl_host_vkCmdEndRenderPass(commandBuffer);
}

/*
 * vkCmdExecuteCommands, id = 47
 */

static void yagl_func_vkCmdExecuteCommands(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    uint32_t commandBufferCount;
    const VkCommandBuffer *pCommandBuffers;
    VkCommandBuffer *tmp_pCommandBuffers;
    size_t i0 = 0;
    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    commandBufferCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pCommandBuffers = yagl_transport_get_tmp_buff(t, sizeof(VkCommandBuffer), commandBufferCount);

    for (i0 = 0; i0 < commandBufferCount; ++i0) {
        tmp_pCommandBuffers[i0] = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    }
    pCommandBuffers = (VkCommandBuffer *) tmp_pCommandBuffers;
    yagl_host_vkCmdExecuteCommands(commandBuffer, commandBufferCount, pCommandBuffers);
}

/*
 * vkDeleteObjects, id = 48
 */

static void yagl_func_vkDeleteObjects(struct yagl_transport *t)
{
    uint32_t objectCount;
    const yagl_vk_object_name *objects;
    objectCount = 0;
    yagl_transport_get_out_array(t, sizeof(yagl_vk_object_name), (const void **) &objects, (int32_t *) &objectCount);
    yagl_host_vkDeleteObjects(objectCount, objects);
}

/*
 * vkCreateBuffer, id = 49
 */

static void yagl_func_vkCreateBuffer(struct yagl_transport *t)
{
    yagl_vk_object_name buffer_name;
    const VkBufferCreateInfo *pCreateInfo;
    VkBufferCreateInfo *tmp_pCreateInfo;
    VkResult *vkCreateBuffer_ret;

    buffer_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkBufferCreateInfo), 1);
    tmp_pCreateInfo->sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    tmp_pCreateInfo->pNext = NULL;
    tmp_pCreateInfo->flags = (VkBufferCreateFlags)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->size = (VkDeviceSize)yagl_transport_get_out_uint64_t(t);
    tmp_pCreateInfo->usage = (VkBufferUsageFlags)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->sharingMode = (VkSharingMode)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->queueFamilyIndexCount = 0;
    yagl_transport_get_out_array(t, sizeof(uint32_t), (const void **) &tmp_pCreateInfo->pQueueFamilyIndices, (int32_t *) &tmp_pCreateInfo->queueFamilyIndexCount);
    pCreateInfo = tmp_pCreateInfo;
    yagl_transport_get_in_arg(t, (void **) &vkCreateBuffer_ret);
    *vkCreateBuffer_ret = yagl_host_vkCreateBuffer(buffer_name, pCreateInfo);
}

/*
 * vkBindBufferMemory, id = 50
 */

static void yagl_func_vkBindBufferMemory(struct yagl_transport *t)
{
    VkBuffer buffer;
    VkDeviceMemory memory;
    VkDeviceSize memoryOffset;
    VkResult *vkBindBufferMemory_ret;

    buffer = YAGL_VK_GET_HANDLE_NODISP(VkBuffer, yagl_transport_get_out_vk_object(t));
    memory = YAGL_VK_GET_HANDLE_NODISP(VkDeviceMemory, yagl_transport_get_out_vk_object(t));
    memoryOffset = (VkDeviceSize)yagl_transport_get_out_uint64_t(t);
    yagl_transport_get_in_arg(t, (void **) &vkBindBufferMemory_ret);
    *vkBindBufferMemory_ret = yagl_host_vkBindBufferMemory(buffer, memory, memoryOffset);
}

/*
 * vkCreateBufferView, id = 51
 */

static void yagl_func_vkCreateBufferView(struct yagl_transport *t)
{
    yagl_vk_object_name buffer_view_name;
    const VkBufferViewCreateInfo *pCreateInfo;
    VkBufferViewCreateInfo *tmp_pCreateInfo;
    packed_VkBufferViewCreateInfo *packed_pCreateInfo;
    VkResult *vkCreateBufferView_ret;

    buffer_view_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkBufferViewCreateInfo), 1);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfo, sizeof(packed_VkBufferViewCreateInfo) * 1);
    yagl_unpack_VkBufferViewCreateInfo(tmp_pCreateInfo, packed_pCreateInfo);
    pCreateInfo = (const VkBufferViewCreateInfo *)tmp_pCreateInfo;
    yagl_transport_get_in_arg(t, (void **) &vkCreateBufferView_ret);
    *vkCreateBufferView_ret = yagl_host_vkCreateBufferView(buffer_view_name, pCreateInfo);
}

/*
 * vkCreateImage, id = 52
 */

static void yagl_func_vkCreateImage(struct yagl_transport *t)
{
    yagl_vk_object_name image_name;
    const VkImageCreateInfo *pCreateInfo;
    VkImageCreateInfo *tmp_pCreateInfo;
    packed_VkExtent3D *packed_pCreateInfo_extent;
    VkResult *vkCreateImage_ret;

    image_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkImageCreateInfo), 1);
    tmp_pCreateInfo->sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    tmp_pCreateInfo->pNext = NULL;
    tmp_pCreateInfo->flags = (VkImageCreateFlags)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->imageType = (VkImageType)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->format = (VkFormat)yagl_transport_get_out_uint32_t(t);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfo_extent, sizeof(packed_VkExtent3D) * 1);
    yagl_unpack_VkExtent3D(&tmp_pCreateInfo->extent, packed_pCreateInfo_extent);
    tmp_pCreateInfo->mipLevels = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->arrayLayers = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->samples = (VkSampleCountFlagBits)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->tiling = (VkImageTiling)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->usage = (VkImageUsageFlags)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->sharingMode = (VkSharingMode)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->queueFamilyIndexCount = 0;
    yagl_transport_get_out_array(t, sizeof(uint32_t), (const void **) &tmp_pCreateInfo->pQueueFamilyIndices, (int32_t *) &tmp_pCreateInfo->queueFamilyIndexCount);
    tmp_pCreateInfo->initialLayout = (VkImageLayout)yagl_transport_get_out_uint32_t(t);
    pCreateInfo = tmp_pCreateInfo;
    yagl_transport_get_in_arg(t, (void **) &vkCreateImage_ret);
    *vkCreateImage_ret = yagl_host_vkCreateImage(image_name, pCreateInfo);
}

/*
 * vkBindImageMemory, id = 53
 */

static void yagl_func_vkBindImageMemory(struct yagl_transport *t)
{
    VkImage image;
    VkDeviceMemory memory;
    VkDeviceSize deviceOffset;
    VkResult *vkBindImageMemory_ret;

    image = YAGL_VK_GET_HANDLE_NODISP(VkImage, yagl_transport_get_out_vk_object(t));
    memory = YAGL_VK_GET_HANDLE_NODISP(VkDeviceMemory, yagl_transport_get_out_vk_object(t));
    deviceOffset = (VkDeviceSize)yagl_transport_get_out_uint64_t(t);
    yagl_transport_get_in_arg(t, (void **) &vkBindImageMemory_ret);
    *vkBindImageMemory_ret = yagl_host_vkBindImageMemory(image, memory, deviceOffset);
}

/*
 * vkGetImageSubresourceLayout, id = 54
 */

static void yagl_func_vkGetImageSubresourceLayout(struct yagl_transport *t)
{
    VkImage image;
    const VkImageSubresource *pSubresource;
    VkSubresourceLayout *pLayout;
    VkImageSubresource *tmp_pSubresource;
    VkSubresourceLayout tmp_pLayout;
    packed_VkImageSubresource *packed_pSubresource;
    packed_VkSubresourceLayout *packed_pLayout;
    image = YAGL_VK_GET_HANDLE_NODISP(VkImage, yagl_transport_get_out_vk_object(t));
    tmp_pSubresource = yagl_transport_get_tmp_buff(t, sizeof(VkImageSubresource), 1);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pSubresource, sizeof(packed_VkImageSubresource) * 1);
    yagl_unpack_VkImageSubresource(tmp_pSubresource, packed_pSubresource);
    pSubresource = (const VkImageSubresource *)tmp_pSubresource;
    pLayout = &tmp_pLayout;
    yagl_transport_get_in_struct(t, (void **) &packed_pLayout, sizeof(packed_VkSubresourceLayout));
    yagl_host_vkGetImageSubresourceLayout(image, pSubresource, pLayout);
    yagl_pack_VkSubresourceLayout(packed_pLayout, pLayout);
}

/*
 * vkCreateImageView, id = 55
 */

static void yagl_func_vkCreateImageView(struct yagl_transport *t)
{
    yagl_vk_object_name image_view_name;
    const VkImageViewCreateInfo *pCreateInfo;
    VkImageViewCreateInfo *tmp_pCreateInfo;
    packed_VkImageViewCreateInfo *packed_pCreateInfo;
    VkResult *vkCreateImageView_ret;

    image_view_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkImageViewCreateInfo), 1);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfo, sizeof(packed_VkImageViewCreateInfo) * 1);
    yagl_unpack_VkImageViewCreateInfo(tmp_pCreateInfo, packed_pCreateInfo);
    pCreateInfo = (const VkImageViewCreateInfo *)tmp_pCreateInfo;
    yagl_transport_get_in_arg(t, (void **) &vkCreateImageView_ret);
    *vkCreateImageView_ret = yagl_host_vkCreateImageView(image_view_name, pCreateInfo);
}

/*
 * vkCreateSemaphore, id = 56
 */

static void yagl_func_vkCreateSemaphore(struct yagl_transport *t)
{
    yagl_vk_object_name semaphore_name;
    const VkSemaphoreCreateInfo *pCreateInfo;
    VkSemaphoreCreateInfo *tmp_pCreateInfo;
    packed_VkSemaphoreCreateInfo *packed_pCreateInfo;
    VkResult *vkCreateSemaphore_ret;

    semaphore_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkSemaphoreCreateInfo), 1);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfo, sizeof(packed_VkSemaphoreCreateInfo) * 1);
    yagl_unpack_VkSemaphoreCreateInfo(tmp_pCreateInfo, packed_pCreateInfo);
    pCreateInfo = (const VkSemaphoreCreateInfo *)tmp_pCreateInfo;
    yagl_transport_get_in_arg(t, (void **) &vkCreateSemaphore_ret);
    *vkCreateSemaphore_ret = yagl_host_vkCreateSemaphore(semaphore_name, pCreateInfo);
}

/*
 * vkCreateEvent, id = 57
 */

static void yagl_func_vkCreateEvent(struct yagl_transport *t)
{
    yagl_vk_object_name event_name;
    const VkEventCreateInfo *pCreateInfo;
    VkEventCreateInfo *tmp_pCreateInfo;
    packed_VkEventCreateInfo *packed_pCreateInfo;
    VkResult *vkCreateEvent_ret;

    event_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkEventCreateInfo), 1);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfo, sizeof(packed_VkEventCreateInfo) * 1);
    yagl_unpack_VkEventCreateInfo(tmp_pCreateInfo, packed_pCreateInfo);
    pCreateInfo = (const VkEventCreateInfo *)tmp_pCreateInfo;
    yagl_transport_get_in_arg(t, (void **) &vkCreateEvent_ret);
    *vkCreateEvent_ret = yagl_host_vkCreateEvent(event_name, pCreateInfo);
}

/*
 * vkGetEventStatus, id = 58
 */

static void yagl_func_vkGetEventStatus(struct yagl_transport *t)
{
    VkEvent event;
    VkResult *vkGetEventStatus_ret;

    event = YAGL_VK_GET_HANDLE_NODISP(VkEvent, yagl_transport_get_out_vk_object(t));
    yagl_transport_get_in_arg(t, (void **) &vkGetEventStatus_ret);
    *vkGetEventStatus_ret = yagl_host_vkGetEventStatus(event);
}

/*
 * vkSetEvent, id = 59
 */

static void yagl_func_vkSetEvent(struct yagl_transport *t)
{
    VkEvent event;
    VkResult *vkSetEvent_ret;

    event = YAGL_VK_GET_HANDLE_NODISP(VkEvent, yagl_transport_get_out_vk_object(t));
    yagl_transport_get_in_arg(t, (void **) &vkSetEvent_ret);
    *vkSetEvent_ret = yagl_host_vkSetEvent(event);
}

/*
 * vkResetEvent, id = 60
 */

static void yagl_func_vkResetEvent(struct yagl_transport *t)
{
    VkEvent event;
    VkResult *vkResetEvent_ret;

    event = YAGL_VK_GET_HANDLE_NODISP(VkEvent, yagl_transport_get_out_vk_object(t));
    yagl_transport_get_in_arg(t, (void **) &vkResetEvent_ret);
    *vkResetEvent_ret = yagl_host_vkResetEvent(event);
}

/*
 * vkCreateQueryPool, id = 61
 */

static void yagl_func_vkCreateQueryPool(struct yagl_transport *t)
{
    yagl_vk_object_name query_pool_name;
    const VkQueryPoolCreateInfo *pCreateInfo;
    VkQueryPoolCreateInfo *tmp_pCreateInfo;
    packed_VkQueryPoolCreateInfo *packed_pCreateInfo;
    VkResult *vkCreateQueryPool_ret;

    query_pool_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkQueryPoolCreateInfo), 1);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfo, sizeof(packed_VkQueryPoolCreateInfo) * 1);
    yagl_unpack_VkQueryPoolCreateInfo(tmp_pCreateInfo, packed_pCreateInfo);
    pCreateInfo = (const VkQueryPoolCreateInfo *)tmp_pCreateInfo;
    yagl_transport_get_in_arg(t, (void **) &vkCreateQueryPool_ret);
    *vkCreateQueryPool_ret = yagl_host_vkCreateQueryPool(query_pool_name, pCreateInfo);
}

/*
 * vkGetQueryPoolResults, id = 62
 */

static void yagl_func_vkGetQueryPoolResults(struct yagl_transport *t)
{
    VkQueryPool queryPool;
    uint32_t firstQuery;
    uint32_t queryCount;
    size_t dataSize;
    void *pData;
    VkDeviceSize stride;
    VkQueryResultFlags flags;
    int32_t *dataSize_ptr;
    VkResult *vkGetQueryPoolResults_ret;

    queryPool = YAGL_VK_GET_HANDLE_NODISP(VkQueryPool, yagl_transport_get_out_vk_object(t));
    firstQuery = (uint32_t)yagl_transport_get_out_uint32_t(t);
    queryCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    stride = (VkDeviceSize)yagl_transport_get_out_uint64_t(t);
    flags = (VkQueryResultFlags)yagl_transport_get_out_uint32_t(t);
    yagl_transport_get_in_array(t, 1, (void **) &pData, NULL, (int32_t **)&dataSize_ptr);
    dataSize = *dataSize_ptr;
    yagl_transport_get_in_arg(t, (void **) &vkGetQueryPoolResults_ret);
    *vkGetQueryPoolResults_ret = yagl_host_vkGetQueryPoolResults(queryPool, firstQuery, queryCount, dataSize, pData, stride, flags);
}

/*
 * vkCreateShaderModule, id = 63
 */

static void yagl_func_vkCreateShaderModule(struct yagl_transport *t)
{
    yagl_vk_object_name shader_name;
    const VkShaderModuleCreateInfo *pCreateInfo;
    VkShaderModuleCreateInfo *tmp_pCreateInfo;
    VkResult *vkCreateShaderModule_ret;

    shader_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkShaderModuleCreateInfo), 1);
    tmp_pCreateInfo->sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    tmp_pCreateInfo->pNext = NULL;
    tmp_pCreateInfo->flags = (VkShaderModuleCreateFlags)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->codeSize = 0;
    yagl_transport_get_out_array(t, sizeof(uint32_t), (const void **) &tmp_pCreateInfo->pCode, (int32_t *) &tmp_pCreateInfo->codeSize);
    pCreateInfo = tmp_pCreateInfo;
    yagl_transport_get_in_arg(t, (void **) &vkCreateShaderModule_ret);
    *vkCreateShaderModule_ret = yagl_host_vkCreateShaderModule(shader_name, pCreateInfo);
}

/*
 * vkCreatePipelineCache, id = 64
 */

static void yagl_func_vkCreatePipelineCache(struct yagl_transport *t)
{
    yagl_vk_object_name pipeline_cache_name;
    const VkPipelineCacheCreateInfo *pCreateInfo;
    VkPipelineCacheCreateInfo *tmp_pCreateInfo;
    VkResult *vkCreatePipelineCache_ret;

    pipeline_cache_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkPipelineCacheCreateInfo), 1);
    tmp_pCreateInfo->sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
    tmp_pCreateInfo->pNext = NULL;
    tmp_pCreateInfo->flags = (VkPipelineCacheCreateFlags)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->initialDataSize = 0;
    yagl_transport_get_out_array(t, 1, (const void **) &tmp_pCreateInfo->pInitialData, (int32_t *) &tmp_pCreateInfo->initialDataSize);
    pCreateInfo = tmp_pCreateInfo;
    yagl_transport_get_in_arg(t, (void **) &vkCreatePipelineCache_ret);
    *vkCreatePipelineCache_ret = yagl_host_vkCreatePipelineCache(pipeline_cache_name, pCreateInfo);
}

/*
 * vkGetPipelineCacheData, id = 65
 */

static void yagl_func_vkGetPipelineCacheData(struct yagl_transport *t)
{
    VkPipelineCache pipelineCache;
    size_t *pDataSize;
    void *pData;
    VkResult *vkGetPipelineCacheData_ret;

    pipelineCache = YAGL_VK_GET_HANDLE_NODISP(VkPipelineCache, yagl_transport_get_out_vk_object(t));
    yagl_transport_get_in_array(t, 1, (void **) &pData, NULL, (int32_t **)&pDataSize);
    yagl_transport_get_in_arg(t, (void **) &vkGetPipelineCacheData_ret);
    *vkGetPipelineCacheData_ret = yagl_host_vkGetPipelineCacheData(pipelineCache, pDataSize, pData);
}

/*
 * vkMergePipelineCaches, id = 66
 */

static void yagl_func_vkMergePipelineCaches(struct yagl_transport *t)
{
    VkPipelineCache dstCache;
    uint32_t srcCacheCount;
    const VkPipelineCache *pSrcCaches;
    VkPipelineCache *tmp_pSrcCaches;
    size_t i0 = 0;
    VkResult *vkMergePipelineCaches_ret;

    dstCache = YAGL_VK_GET_HANDLE_NODISP(VkPipelineCache, yagl_transport_get_out_vk_object(t));
    srcCacheCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pSrcCaches = yagl_transport_get_tmp_buff(t, sizeof(VkPipelineCache), srcCacheCount);

    for (i0 = 0; i0 < srcCacheCount; ++i0) {
        tmp_pSrcCaches[i0] = YAGL_VK_GET_HANDLE_NODISP(VkPipelineCache, yagl_transport_get_out_vk_object(t));
    }
    pSrcCaches = (VkPipelineCache *) tmp_pSrcCaches;
    yagl_transport_get_in_arg(t, (void **) &vkMergePipelineCaches_ret);
    *vkMergePipelineCaches_ret = yagl_host_vkMergePipelineCaches(dstCache, srcCacheCount, pSrcCaches);
}

/*
 * vkCreateGraphicsPipelines, id = 67
 */

static void yagl_func_vkCreateGraphicsPipelines(struct yagl_transport *t)
{
    VkPipelineCache  pipelineCache;
    uint32_t createInfoCount;
    const yagl_vk_object_name *pipeline_names;
    const VkGraphicsPipelineCreateInfo *pCreateInfos;
    VkGraphicsPipelineCreateInfo *tmp_pCreateInfos;
    VkPipelineShaderStageCreateInfo *tmp_pCreateInfos_pStages;
    VkSpecializationInfo *tmp_pCreateInfos_pStages_pSpecializationInfo;
    VkSpecializationMapEntry *tmp_pCreateInfos_pStages_pSpecializationInfo_pMapEntries;
    VkPipelineVertexInputStateCreateInfo *tmp_pCreateInfos_pVertexInputState;
    VkVertexInputBindingDescription *tmp_pCreateInfos_pVertexInputState_pVertexBindingDescriptions;
    VkVertexInputAttributeDescription *tmp_pCreateInfos_pVertexInputState_pVertexAttributeDescriptions;
    VkPipelineInputAssemblyStateCreateInfo *tmp_pCreateInfos_pInputAssemblyState;
    VkPipelineTessellationStateCreateInfo *tmp_pCreateInfos_pTessellationState;
    VkPipelineViewportStateCreateInfo *tmp_pCreateInfos_pViewportState;
    VkViewport *tmp_pCreateInfos_pViewportState_pViewports;
    VkRect2D *tmp_pCreateInfos_pViewportState_pScissors;
    VkPipelineRasterizationStateCreateInfo *tmp_pCreateInfos_pRasterizationState;
    VkPipelineMultisampleStateCreateInfo *tmp_pCreateInfos_pMultisampleState;
    VkPipelineDepthStencilStateCreateInfo *tmp_pCreateInfos_pDepthStencilState;
    VkPipelineColorBlendStateCreateInfo *tmp_pCreateInfos_pColorBlendState;
    VkPipelineColorBlendAttachmentState *tmp_pCreateInfos_pColorBlendState_pAttachments;
    float *tmp_pCreateInfos_pColorBlendState_blendConstants;
    VkPipelineDynamicStateCreateInfo *tmp_pCreateInfos_pDynamicState;
    packed_VkSpecializationMapEntry *packed_pCreateInfos_pStages_pSpecializationInfo_pMapEntries;
    packed_VkVertexInputBindingDescription *packed_pCreateInfos_pVertexInputState_pVertexBindingDescriptions;
    packed_VkVertexInputAttributeDescription *packed_pCreateInfos_pVertexInputState_pVertexAttributeDescriptions;
    packed_VkPipelineInputAssemblyStateCreateInfo *packed_pCreateInfos_pInputAssemblyState;
    packed_VkPipelineTessellationStateCreateInfo *packed_pCreateInfos_pTessellationState;
    packed_VkViewport *packed_pCreateInfos_pViewportState_pViewports;
    packed_VkRect2D *packed_pCreateInfos_pViewportState_pScissors;
    packed_VkPipelineRasterizationStateCreateInfo *packed_pCreateInfos_pRasterizationState;
    packed_VkPipelineDepthStencilStateCreateInfo *packed_pCreateInfos_pDepthStencilState;
    packed_VkPipelineColorBlendAttachmentState *packed_pCreateInfos_pColorBlendState_pAttachments;
    size_t i0 = 0;
    VkResult *vkCreateGraphicsPipelines_ret;

     pipelineCache = YAGL_VK_GET_HANDLE_NODISP(VkPipelineCache, yagl_transport_get_out_vk_object(t));
    createInfoCount = 0;
    yagl_transport_get_out_array(t, sizeof(yagl_vk_object_name), (const void **) &pipeline_names, (int32_t *) &createInfoCount);
    tmp_pCreateInfos = yagl_transport_get_tmp_buff(t, sizeof(VkGraphicsPipelineCreateInfo), createInfoCount);

    for (i0 = 0; i0 < createInfoCount; ++i0) {
        size_t i1= 0;

        tmp_pCreateInfos[i0].sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        tmp_pCreateInfos[i0].pNext = NULL;
        tmp_pCreateInfos[i0].flags = (VkPipelineCreateFlags)yagl_transport_get_out_uint32_t(t);
        tmp_pCreateInfos[i0].stageCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
        tmp_pCreateInfos_pStages = yagl_transport_get_tmp_buff(t, sizeof(VkPipelineShaderStageCreateInfo), tmp_pCreateInfos[i0].stageCount);

        for (i1 = 0; i1 < tmp_pCreateInfos[i0].stageCount; ++i1) {
            size_t i2= 0;

            tmp_pCreateInfos_pStages[i1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            tmp_pCreateInfos_pStages[i1].pNext = NULL;
            tmp_pCreateInfos_pStages[i1].flags = (VkPipelineShaderStageCreateFlags)yagl_transport_get_out_uint32_t(t);
            tmp_pCreateInfos_pStages[i1].stage = (VkShaderStageFlagBits)yagl_transport_get_out_uint32_t(t);
            tmp_pCreateInfos_pStages[i1].module = YAGL_VK_GET_HANDLE_NODISP(VkShaderModule, yagl_transport_get_out_vk_object(t));
            yagl_transport_get_out_array(t, sizeof(char), (const void **) &tmp_pCreateInfos_pStages[i1].pName, (int32_t *) NULL);
            if (yagl_transport_get_out_uintptr_t(t)) {
                tmp_pCreateInfos_pStages_pSpecializationInfo = yagl_transport_get_tmp_buff(t, sizeof(VkSpecializationInfo), 1);
                tmp_pCreateInfos_pStages_pSpecializationInfo->mapEntryCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
                if (yagl_transport_get_out_uintptr_t(t)) {
                    tmp_pCreateInfos_pStages_pSpecializationInfo_pMapEntries = yagl_transport_get_tmp_buff(t, sizeof(VkSpecializationMapEntry), tmp_pCreateInfos_pStages_pSpecializationInfo->mapEntryCount);
                    yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfos_pStages_pSpecializationInfo_pMapEntries, sizeof(packed_VkSpecializationMapEntry) * tmp_pCreateInfos_pStages_pSpecializationInfo->mapEntryCount);

                    for (i2 = 0; i2 < tmp_pCreateInfos_pStages_pSpecializationInfo->mapEntryCount; ++i2) {
                        yagl_unpack_VkSpecializationMapEntry(&tmp_pCreateInfos_pStages_pSpecializationInfo_pMapEntries[i2], &packed_pCreateInfos_pStages_pSpecializationInfo_pMapEntries[i2]);
                    }
                    tmp_pCreateInfos_pStages_pSpecializationInfo->pMapEntries = (const VkSpecializationMapEntry *)tmp_pCreateInfos_pStages_pSpecializationInfo_pMapEntries;
                } else {
                    tmp_pCreateInfos_pStages_pSpecializationInfo->pMapEntries = NULL;
                }
                tmp_pCreateInfos_pStages_pSpecializationInfo->dataSize = 0;
                yagl_transport_get_out_array(t, 1, (const void **) &tmp_pCreateInfos_pStages_pSpecializationInfo->pData, (int32_t *) &tmp_pCreateInfos_pStages_pSpecializationInfo->dataSize);
                tmp_pCreateInfos_pStages[i1].pSpecializationInfo = tmp_pCreateInfos_pStages_pSpecializationInfo;
            } else {
                tmp_pCreateInfos_pStages[i1].pSpecializationInfo = NULL;
            }
        }
        tmp_pCreateInfos[i0].pStages = (VkPipelineShaderStageCreateInfo *) tmp_pCreateInfos_pStages;
        tmp_pCreateInfos_pVertexInputState = yagl_transport_get_tmp_buff(t, sizeof(VkPipelineVertexInputStateCreateInfo), 1);
        tmp_pCreateInfos_pVertexInputState->sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        tmp_pCreateInfos_pVertexInputState->pNext = NULL;
        tmp_pCreateInfos_pVertexInputState->flags = (VkPipelineVertexInputStateCreateFlags)yagl_transport_get_out_uint32_t(t);
        tmp_pCreateInfos_pVertexInputState->vertexBindingDescriptionCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
        tmp_pCreateInfos_pVertexInputState_pVertexBindingDescriptions = yagl_transport_get_tmp_buff(t, sizeof(VkVertexInputBindingDescription), tmp_pCreateInfos_pVertexInputState->vertexBindingDescriptionCount);
        yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfos_pVertexInputState_pVertexBindingDescriptions, sizeof(packed_VkVertexInputBindingDescription) * tmp_pCreateInfos_pVertexInputState->vertexBindingDescriptionCount);

        for (i1 = 0; i1 < tmp_pCreateInfos_pVertexInputState->vertexBindingDescriptionCount; ++i1) {
            yagl_unpack_VkVertexInputBindingDescription(&tmp_pCreateInfos_pVertexInputState_pVertexBindingDescriptions[i1], &packed_pCreateInfos_pVertexInputState_pVertexBindingDescriptions[i1]);
        }
        tmp_pCreateInfos_pVertexInputState->pVertexBindingDescriptions = (const VkVertexInputBindingDescription *)tmp_pCreateInfos_pVertexInputState_pVertexBindingDescriptions;
        tmp_pCreateInfos_pVertexInputState->vertexAttributeDescriptionCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
        tmp_pCreateInfos_pVertexInputState_pVertexAttributeDescriptions = yagl_transport_get_tmp_buff(t, sizeof(VkVertexInputAttributeDescription), tmp_pCreateInfos_pVertexInputState->vertexAttributeDescriptionCount);
        yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfos_pVertexInputState_pVertexAttributeDescriptions, sizeof(packed_VkVertexInputAttributeDescription) * tmp_pCreateInfos_pVertexInputState->vertexAttributeDescriptionCount);

        for (i1 = 0; i1 < tmp_pCreateInfos_pVertexInputState->vertexAttributeDescriptionCount; ++i1) {
            yagl_unpack_VkVertexInputAttributeDescription(&tmp_pCreateInfos_pVertexInputState_pVertexAttributeDescriptions[i1], &packed_pCreateInfos_pVertexInputState_pVertexAttributeDescriptions[i1]);
        }
        tmp_pCreateInfos_pVertexInputState->pVertexAttributeDescriptions = (const VkVertexInputAttributeDescription *)tmp_pCreateInfos_pVertexInputState_pVertexAttributeDescriptions;
        tmp_pCreateInfos[i0].pVertexInputState = tmp_pCreateInfos_pVertexInputState;
        tmp_pCreateInfos_pInputAssemblyState = yagl_transport_get_tmp_buff(t, sizeof(VkPipelineInputAssemblyStateCreateInfo), 1);
        yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfos_pInputAssemblyState, sizeof(packed_VkPipelineInputAssemblyStateCreateInfo) * 1);
        yagl_unpack_VkPipelineInputAssemblyStateCreateInfo(tmp_pCreateInfos_pInputAssemblyState, packed_pCreateInfos_pInputAssemblyState);
        tmp_pCreateInfos[i0].pInputAssemblyState = (const VkPipelineInputAssemblyStateCreateInfo *)tmp_pCreateInfos_pInputAssemblyState;
        if (yagl_transport_get_out_uintptr_t(t)) {
            tmp_pCreateInfos_pTessellationState = yagl_transport_get_tmp_buff(t, sizeof(VkPipelineTessellationStateCreateInfo), 1);
            yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfos_pTessellationState, sizeof(packed_VkPipelineTessellationStateCreateInfo) * 1);
            yagl_unpack_VkPipelineTessellationStateCreateInfo(tmp_pCreateInfos_pTessellationState, packed_pCreateInfos_pTessellationState);
            tmp_pCreateInfos[i0].pTessellationState = (const VkPipelineTessellationStateCreateInfo *)tmp_pCreateInfos_pTessellationState;
        } else {
            tmp_pCreateInfos[i0].pTessellationState = NULL;
        }
        if (yagl_transport_get_out_uintptr_t(t)) {
            tmp_pCreateInfos_pViewportState = yagl_transport_get_tmp_buff(t, sizeof(VkPipelineViewportStateCreateInfo), 1);
            tmp_pCreateInfos_pViewportState->sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
            tmp_pCreateInfos_pViewportState->pNext = NULL;
            tmp_pCreateInfos_pViewportState->flags = (VkPipelineViewportStateCreateFlags)yagl_transport_get_out_uint32_t(t);
            tmp_pCreateInfos_pViewportState->viewportCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
            if (yagl_transport_get_out_uintptr_t(t)) {
                tmp_pCreateInfos_pViewportState_pViewports = yagl_transport_get_tmp_buff(t, sizeof(VkViewport), tmp_pCreateInfos_pViewportState->viewportCount);
                yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfos_pViewportState_pViewports, sizeof(packed_VkViewport) * tmp_pCreateInfos_pViewportState->viewportCount);

                for (i1 = 0; i1 < tmp_pCreateInfos_pViewportState->viewportCount; ++i1) {
                    yagl_unpack_VkViewport(&tmp_pCreateInfos_pViewportState_pViewports[i1], &packed_pCreateInfos_pViewportState_pViewports[i1]);
                }
                tmp_pCreateInfos_pViewportState->pViewports = (const VkViewport *)tmp_pCreateInfos_pViewportState_pViewports;
            } else {
                tmp_pCreateInfos_pViewportState->pViewports = NULL;
            }
            tmp_pCreateInfos_pViewportState->scissorCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
            if (yagl_transport_get_out_uintptr_t(t)) {
                tmp_pCreateInfos_pViewportState_pScissors = yagl_transport_get_tmp_buff(t, sizeof(VkRect2D), tmp_pCreateInfos_pViewportState->scissorCount);
                yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfos_pViewportState_pScissors, sizeof(packed_VkRect2D) * tmp_pCreateInfos_pViewportState->scissorCount);

                for (i1 = 0; i1 < tmp_pCreateInfos_pViewportState->scissorCount; ++i1) {
                    yagl_unpack_VkRect2D(&tmp_pCreateInfos_pViewportState_pScissors[i1], &packed_pCreateInfos_pViewportState_pScissors[i1]);
                }
                tmp_pCreateInfos_pViewportState->pScissors = (const VkRect2D *)tmp_pCreateInfos_pViewportState_pScissors;
            } else {
                tmp_pCreateInfos_pViewportState->pScissors = NULL;
            }
            tmp_pCreateInfos[i0].pViewportState = tmp_pCreateInfos_pViewportState;
        } else {
            tmp_pCreateInfos[i0].pViewportState = NULL;
        }
        tmp_pCreateInfos_pRasterizationState = yagl_transport_get_tmp_buff(t, sizeof(VkPipelineRasterizationStateCreateInfo), 1);
        yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfos_pRasterizationState, sizeof(packed_VkPipelineRasterizationStateCreateInfo) * 1);
        yagl_unpack_VkPipelineRasterizationStateCreateInfo(tmp_pCreateInfos_pRasterizationState, packed_pCreateInfos_pRasterizationState);
        tmp_pCreateInfos[i0].pRasterizationState = (const VkPipelineRasterizationStateCreateInfo *)tmp_pCreateInfos_pRasterizationState;
        if (yagl_transport_get_out_uintptr_t(t)) {
            tmp_pCreateInfos_pMultisampleState = yagl_transport_get_tmp_buff(t, sizeof(VkPipelineMultisampleStateCreateInfo), 1);
            tmp_pCreateInfos_pMultisampleState->sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
            tmp_pCreateInfos_pMultisampleState->pNext = NULL;
            tmp_pCreateInfos_pMultisampleState->flags = (VkPipelineMultisampleStateCreateFlags)yagl_transport_get_out_uint32_t(t);
            tmp_pCreateInfos_pMultisampleState->sampleShadingEnable = (VkBool32)yagl_transport_get_out_uint32_t(t);
            tmp_pCreateInfos_pMultisampleState->minSampleShading = (float)yagl_transport_get_out_float(t);
            tmp_pCreateInfos_pMultisampleState->rasterizationSamples = 0;
            yagl_transport_get_out_array(t, sizeof(VkSampleMask), (const void **) &tmp_pCreateInfos_pMultisampleState->pSampleMask, (int32_t *) &tmp_pCreateInfos_pMultisampleState->rasterizationSamples);
            tmp_pCreateInfos_pMultisampleState->alphaToCoverageEnable = (VkBool32)yagl_transport_get_out_uint32_t(t);
            tmp_pCreateInfos_pMultisampleState->alphaToOneEnable = (VkBool32)yagl_transport_get_out_uint32_t(t);
            tmp_pCreateInfos[i0].pMultisampleState = tmp_pCreateInfos_pMultisampleState;
        } else {
            tmp_pCreateInfos[i0].pMultisampleState = NULL;
        }
        if (yagl_transport_get_out_uintptr_t(t)) {
            tmp_pCreateInfos_pDepthStencilState = yagl_transport_get_tmp_buff(t, sizeof(VkPipelineDepthStencilStateCreateInfo), 1);
            yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfos_pDepthStencilState, sizeof(packed_VkPipelineDepthStencilStateCreateInfo) * 1);
            yagl_unpack_VkPipelineDepthStencilStateCreateInfo(tmp_pCreateInfos_pDepthStencilState, packed_pCreateInfos_pDepthStencilState);
            tmp_pCreateInfos[i0].pDepthStencilState = (const VkPipelineDepthStencilStateCreateInfo *)tmp_pCreateInfos_pDepthStencilState;
        } else {
            tmp_pCreateInfos[i0].pDepthStencilState = NULL;
        }
        if (yagl_transport_get_out_uintptr_t(t)) {
            tmp_pCreateInfos_pColorBlendState = yagl_transport_get_tmp_buff(t, sizeof(VkPipelineColorBlendStateCreateInfo), 1);
            tmp_pCreateInfos_pColorBlendState->sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
            tmp_pCreateInfos_pColorBlendState->pNext = NULL;
            tmp_pCreateInfos_pColorBlendState->flags = (VkPipelineColorBlendStateCreateFlags)yagl_transport_get_out_uint32_t(t);
            tmp_pCreateInfos_pColorBlendState->logicOpEnable = (VkBool32)yagl_transport_get_out_uint32_t(t);
            tmp_pCreateInfos_pColorBlendState->logicOp = (VkLogicOp)yagl_transport_get_out_uint32_t(t);
            tmp_pCreateInfos_pColorBlendState->attachmentCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
            tmp_pCreateInfos_pColorBlendState_pAttachments = yagl_transport_get_tmp_buff(t, sizeof(VkPipelineColorBlendAttachmentState), tmp_pCreateInfos_pColorBlendState->attachmentCount);
            yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfos_pColorBlendState_pAttachments, sizeof(packed_VkPipelineColorBlendAttachmentState) * tmp_pCreateInfos_pColorBlendState->attachmentCount);

            for (i1 = 0; i1 < tmp_pCreateInfos_pColorBlendState->attachmentCount; ++i1) {
                yagl_unpack_VkPipelineColorBlendAttachmentState(&tmp_pCreateInfos_pColorBlendState_pAttachments[i1], &packed_pCreateInfos_pColorBlendState_pAttachments[i1]);
            }
            tmp_pCreateInfos_pColorBlendState->pAttachments = (const VkPipelineColorBlendAttachmentState *)tmp_pCreateInfos_pColorBlendState_pAttachments;
            yagl_transport_get_out_array(t, sizeof(float), (const void **) &tmp_pCreateInfos_pColorBlendState_blendConstants, (int32_t *) NULL);
            memcpy(&tmp_pCreateInfos_pColorBlendState->blendConstants[0], tmp_pCreateInfos_pColorBlendState_blendConstants, sizeof(float) * 4);
            tmp_pCreateInfos[i0].pColorBlendState = tmp_pCreateInfos_pColorBlendState;
        } else {
            tmp_pCreateInfos[i0].pColorBlendState = NULL;
        }
        if (yagl_transport_get_out_uintptr_t(t)) {
            tmp_pCreateInfos_pDynamicState = yagl_transport_get_tmp_buff(t, sizeof(VkPipelineDynamicStateCreateInfo), 1);
            tmp_pCreateInfos_pDynamicState->sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
            tmp_pCreateInfos_pDynamicState->pNext = NULL;
            tmp_pCreateInfos_pDynamicState->flags = (VkPipelineDynamicStateCreateFlags)yagl_transport_get_out_uint32_t(t);
            tmp_pCreateInfos_pDynamicState->dynamicStateCount = 0;
            yagl_transport_get_out_array(t, sizeof(VkDynamicState), (const void **) &tmp_pCreateInfos_pDynamicState->pDynamicStates, (int32_t *) &tmp_pCreateInfos_pDynamicState->dynamicStateCount);
            tmp_pCreateInfos[i0].pDynamicState = tmp_pCreateInfos_pDynamicState;
        } else {
            tmp_pCreateInfos[i0].pDynamicState = NULL;
        }
        tmp_pCreateInfos[i0].layout = YAGL_VK_GET_HANDLE_NODISP(VkPipelineLayout, yagl_transport_get_out_vk_object(t));
        tmp_pCreateInfos[i0].renderPass = YAGL_VK_GET_HANDLE_NODISP(VkRenderPass, yagl_transport_get_out_vk_object(t));
        tmp_pCreateInfos[i0].subpass = (uint32_t)yagl_transport_get_out_uint32_t(t);
        tmp_pCreateInfos[i0].basePipelineHandle = YAGL_VK_GET_HANDLE_NODISP(VkPipeline, yagl_transport_get_out_vk_object(t));
        tmp_pCreateInfos[i0].basePipelineIndex = (int32_t)yagl_transport_get_out_uint32_t(t);
    }
    pCreateInfos = (VkGraphicsPipelineCreateInfo *) tmp_pCreateInfos;
    yagl_transport_get_in_arg(t, (void **) &vkCreateGraphicsPipelines_ret);
    *vkCreateGraphicsPipelines_ret = yagl_host_vkCreateGraphicsPipelines( pipelineCache, createInfoCount, pipeline_names, pCreateInfos);
}

/*
 * vkCreateComputePipelines, id = 68
 */

static void yagl_func_vkCreateComputePipelines(struct yagl_transport *t)
{
    VkPipelineCache  pipelineCache;
    uint32_t createInfoCount;
    const yagl_vk_object_name *pipeline_names;
    const VkComputePipelineCreateInfo *pCreateInfos;
    VkComputePipelineCreateInfo *tmp_pCreateInfos;
    VkSpecializationInfo *tmp_pCreateInfos_stage_pSpecializationInfo;
    VkSpecializationMapEntry *tmp_pCreateInfos_stage_pSpecializationInfo_pMapEntries;
    packed_VkSpecializationMapEntry *packed_pCreateInfos_stage_pSpecializationInfo_pMapEntries;
    size_t i0 = 0;
    VkResult *vkCreateComputePipelines_ret;

     pipelineCache = YAGL_VK_GET_HANDLE_NODISP(VkPipelineCache, yagl_transport_get_out_vk_object(t));
    createInfoCount = 0;
    yagl_transport_get_out_array(t, sizeof(yagl_vk_object_name), (const void **) &pipeline_names, (int32_t *) &createInfoCount);
    tmp_pCreateInfos = yagl_transport_get_tmp_buff(t, sizeof(VkComputePipelineCreateInfo), createInfoCount);

    for (i0 = 0; i0 < createInfoCount; ++i0) {
        size_t i1= 0;

        tmp_pCreateInfos[i0].sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
        tmp_pCreateInfos[i0].pNext = NULL;
        tmp_pCreateInfos[i0].flags = (VkPipelineCreateFlags)yagl_transport_get_out_uint32_t(t);
        tmp_pCreateInfos[i0].stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        tmp_pCreateInfos[i0].stage.pNext = NULL;
        tmp_pCreateInfos[i0].stage.flags = (VkPipelineShaderStageCreateFlags)yagl_transport_get_out_uint32_t(t);
        tmp_pCreateInfos[i0].stage.stage = (VkShaderStageFlagBits)yagl_transport_get_out_uint32_t(t);
        tmp_pCreateInfos[i0].stage.module = YAGL_VK_GET_HANDLE_NODISP(VkShaderModule, yagl_transport_get_out_vk_object(t));
        yagl_transport_get_out_array(t, sizeof(char), (const void **) &tmp_pCreateInfos[i0].stage.pName, (int32_t *) NULL);
        if (yagl_transport_get_out_uintptr_t(t)) {
            tmp_pCreateInfos_stage_pSpecializationInfo = yagl_transport_get_tmp_buff(t, sizeof(VkSpecializationInfo), 1);
            tmp_pCreateInfos_stage_pSpecializationInfo->mapEntryCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
            if (yagl_transport_get_out_uintptr_t(t)) {
                tmp_pCreateInfos_stage_pSpecializationInfo_pMapEntries = yagl_transport_get_tmp_buff(t, sizeof(VkSpecializationMapEntry), tmp_pCreateInfos_stage_pSpecializationInfo->mapEntryCount);
                yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfos_stage_pSpecializationInfo_pMapEntries, sizeof(packed_VkSpecializationMapEntry) * tmp_pCreateInfos_stage_pSpecializationInfo->mapEntryCount);

                for (i1 = 0; i1 < tmp_pCreateInfos_stage_pSpecializationInfo->mapEntryCount; ++i1) {
                    yagl_unpack_VkSpecializationMapEntry(&tmp_pCreateInfos_stage_pSpecializationInfo_pMapEntries[i1], &packed_pCreateInfos_stage_pSpecializationInfo_pMapEntries[i1]);
                }
                tmp_pCreateInfos_stage_pSpecializationInfo->pMapEntries = (const VkSpecializationMapEntry *)tmp_pCreateInfos_stage_pSpecializationInfo_pMapEntries;
            } else {
                tmp_pCreateInfos_stage_pSpecializationInfo->pMapEntries = NULL;
            }
            tmp_pCreateInfos_stage_pSpecializationInfo->dataSize = 0;
            yagl_transport_get_out_array(t, 1, (const void **) &tmp_pCreateInfos_stage_pSpecializationInfo->pData, (int32_t *) &tmp_pCreateInfos_stage_pSpecializationInfo->dataSize);
            tmp_pCreateInfos[i0].stage.pSpecializationInfo = tmp_pCreateInfos_stage_pSpecializationInfo;
        } else {
            tmp_pCreateInfos[i0].stage.pSpecializationInfo = NULL;
        }
        tmp_pCreateInfos[i0].layout = YAGL_VK_GET_HANDLE_NODISP(VkPipelineLayout, yagl_transport_get_out_vk_object(t));
        tmp_pCreateInfos[i0].basePipelineHandle = YAGL_VK_GET_HANDLE_NODISP(VkPipeline, yagl_transport_get_out_vk_object(t));
        tmp_pCreateInfos[i0].basePipelineIndex = (int32_t)yagl_transport_get_out_uint32_t(t);
    }
    pCreateInfos = (VkComputePipelineCreateInfo *) tmp_pCreateInfos;
    yagl_transport_get_in_arg(t, (void **) &vkCreateComputePipelines_ret);
    *vkCreateComputePipelines_ret = yagl_host_vkCreateComputePipelines( pipelineCache, createInfoCount, pipeline_names, pCreateInfos);
}

/*
 * vkCreatePipelineLayout, id = 69
 */

static void yagl_func_vkCreatePipelineLayout(struct yagl_transport *t)
{
    yagl_vk_object_name pipeline_layout_name;
    const VkPipelineLayoutCreateInfo *pCreateInfo;
    VkPipelineLayoutCreateInfo *tmp_pCreateInfo;
    VkDescriptorSetLayout *tmp_pCreateInfo_pSetLayouts;
    VkPushConstantRange *tmp_pCreateInfo_pPushConstantRanges;
    packed_VkPushConstantRange *packed_pCreateInfo_pPushConstantRanges;
    size_t i0 = 0;
    VkResult *vkCreatePipelineLayout_ret;

    pipeline_layout_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkPipelineLayoutCreateInfo), 1);
    tmp_pCreateInfo->sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    tmp_pCreateInfo->pNext = NULL;
    tmp_pCreateInfo->flags = (VkPipelineLayoutCreateFlags)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->setLayoutCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo_pSetLayouts = yagl_transport_get_tmp_buff(t, sizeof(VkDescriptorSetLayout), tmp_pCreateInfo->setLayoutCount);

    for (i0 = 0; i0 < tmp_pCreateInfo->setLayoutCount; ++i0) {
        tmp_pCreateInfo_pSetLayouts[i0] = YAGL_VK_GET_HANDLE_NODISP(VkDescriptorSetLayout, yagl_transport_get_out_vk_object(t));
    }
    tmp_pCreateInfo->pSetLayouts = (VkDescriptorSetLayout *) tmp_pCreateInfo_pSetLayouts;
    tmp_pCreateInfo->pushConstantRangeCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo_pPushConstantRanges = yagl_transport_get_tmp_buff(t, sizeof(VkPushConstantRange), tmp_pCreateInfo->pushConstantRangeCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfo_pPushConstantRanges, sizeof(packed_VkPushConstantRange) * tmp_pCreateInfo->pushConstantRangeCount);

    for (i0 = 0; i0 < tmp_pCreateInfo->pushConstantRangeCount; ++i0) {
        yagl_unpack_VkPushConstantRange(&tmp_pCreateInfo_pPushConstantRanges[i0], &packed_pCreateInfo_pPushConstantRanges[i0]);
    }
    tmp_pCreateInfo->pPushConstantRanges = (const VkPushConstantRange *)tmp_pCreateInfo_pPushConstantRanges;
    pCreateInfo = tmp_pCreateInfo;
    yagl_transport_get_in_arg(t, (void **) &vkCreatePipelineLayout_ret);
    *vkCreatePipelineLayout_ret = yagl_host_vkCreatePipelineLayout(pipeline_layout_name, pCreateInfo);
}

/*
 * vkCreateSampler, id = 70
 */

static void yagl_func_vkCreateSampler(struct yagl_transport *t)
{
    yagl_vk_object_name sampler_name;
    const VkSamplerCreateInfo *pCreateInfo;
    VkSamplerCreateInfo *tmp_pCreateInfo;
    packed_VkSamplerCreateInfo *packed_pCreateInfo;
    VkResult *vkCreateSampler_ret;

    sampler_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkSamplerCreateInfo), 1);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfo, sizeof(packed_VkSamplerCreateInfo) * 1);
    yagl_unpack_VkSamplerCreateInfo(tmp_pCreateInfo, packed_pCreateInfo);
    pCreateInfo = (const VkSamplerCreateInfo *)tmp_pCreateInfo;
    yagl_transport_get_in_arg(t, (void **) &vkCreateSampler_ret);
    *vkCreateSampler_ret = yagl_host_vkCreateSampler(sampler_name, pCreateInfo);
}

/*
 * vkCreateDescriptorSetLayout, id = 71
 */

static void yagl_func_vkCreateDescriptorSetLayout(struct yagl_transport *t)
{
    yagl_vk_object_name layout_name;
    const VkDescriptorSetLayoutCreateInfo *pCreateInfo;
    VkDescriptorSetLayoutCreateInfo *tmp_pCreateInfo;
    VkDescriptorSetLayoutBinding *tmp_pCreateInfo_pBindings;
    VkSampler *tmp_pCreateInfo_pBindings_pImmutableSamplers;
    size_t i0 = 0;
    VkResult *vkCreateDescriptorSetLayout_ret;

    layout_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkDescriptorSetLayoutCreateInfo), 1);
    tmp_pCreateInfo->sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    tmp_pCreateInfo->pNext = NULL;
    tmp_pCreateInfo->flags = (VkDescriptorSetLayoutCreateFlags)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->bindingCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo_pBindings = yagl_transport_get_tmp_buff(t, sizeof(VkDescriptorSetLayoutBinding), tmp_pCreateInfo->bindingCount);

    for (i0 = 0; i0 < tmp_pCreateInfo->bindingCount; ++i0) {
        size_t i1= 0;

        tmp_pCreateInfo_pBindings[i0].binding = (uint32_t)yagl_transport_get_out_uint32_t(t);
        tmp_pCreateInfo_pBindings[i0].descriptorType = (VkDescriptorType)yagl_transport_get_out_uint32_t(t);
        tmp_pCreateInfo_pBindings[i0].descriptorCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
        tmp_pCreateInfo_pBindings[i0].stageFlags = (VkShaderStageFlags)yagl_transport_get_out_uint32_t(t);
        if (yagl_transport_get_out_uintptr_t(t)) {
            tmp_pCreateInfo_pBindings_pImmutableSamplers = yagl_transport_get_tmp_buff(t, sizeof(VkSampler), tmp_pCreateInfo_pBindings[i0].descriptorCount);

            for (i1 = 0; i1 < tmp_pCreateInfo_pBindings[i0].descriptorCount; ++i1) {
                tmp_pCreateInfo_pBindings_pImmutableSamplers[i1] = YAGL_VK_GET_HANDLE_NODISP(VkSampler, yagl_transport_get_out_vk_object(t));
            }
            tmp_pCreateInfo_pBindings[i0].pImmutableSamplers = (VkSampler *) tmp_pCreateInfo_pBindings_pImmutableSamplers;
        } else {
            tmp_pCreateInfo_pBindings[i0].pImmutableSamplers = NULL;
        }
    }
    tmp_pCreateInfo->pBindings = (VkDescriptorSetLayoutBinding *) tmp_pCreateInfo_pBindings;
    pCreateInfo = tmp_pCreateInfo;
    yagl_transport_get_in_arg(t, (void **) &vkCreateDescriptorSetLayout_ret);
    *vkCreateDescriptorSetLayout_ret = yagl_host_vkCreateDescriptorSetLayout(layout_name, pCreateInfo);
}

/*
 * vkCreateDescriptorPool, id = 72
 */

static void yagl_func_vkCreateDescriptorPool(struct yagl_transport *t)
{
    yagl_vk_object_name pool_name;
    const VkDescriptorPoolCreateInfo *pCreateInfo;
    VkDescriptorPoolCreateInfo *tmp_pCreateInfo;
    VkDescriptorPoolSize *tmp_pCreateInfo_pPoolSizes;
    packed_VkDescriptorPoolSize *packed_pCreateInfo_pPoolSizes;
    size_t i0 = 0;
    VkResult *vkCreateDescriptorPool_ret;

    pool_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkDescriptorPoolCreateInfo), 1);
    tmp_pCreateInfo->sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    tmp_pCreateInfo->pNext = NULL;
    tmp_pCreateInfo->flags = (VkDescriptorPoolCreateFlags)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->maxSets = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->poolSizeCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo_pPoolSizes = yagl_transport_get_tmp_buff(t, sizeof(VkDescriptorPoolSize), tmp_pCreateInfo->poolSizeCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfo_pPoolSizes, sizeof(packed_VkDescriptorPoolSize) * tmp_pCreateInfo->poolSizeCount);

    for (i0 = 0; i0 < tmp_pCreateInfo->poolSizeCount; ++i0) {
        yagl_unpack_VkDescriptorPoolSize(&tmp_pCreateInfo_pPoolSizes[i0], &packed_pCreateInfo_pPoolSizes[i0]);
    }
    tmp_pCreateInfo->pPoolSizes = (const VkDescriptorPoolSize *)tmp_pCreateInfo_pPoolSizes;
    pCreateInfo = tmp_pCreateInfo;
    yagl_transport_get_in_arg(t, (void **) &vkCreateDescriptorPool_ret);
    *vkCreateDescriptorPool_ret = yagl_host_vkCreateDescriptorPool(pool_name, pCreateInfo);
}

/*
 * vkResetDescriptorPool, id = 73
 */

static void yagl_func_vkResetDescriptorPool(struct yagl_transport *t)
{
    VkDescriptorPool descriptorPool;
    VkDescriptorPoolResetFlags flags;
    VkResult *vkResetDescriptorPool_ret;

    descriptorPool = YAGL_VK_GET_HANDLE_NODISP(VkDescriptorPool, yagl_transport_get_out_vk_object(t));
    flags = (VkDescriptorPoolResetFlags)yagl_transport_get_out_uint32_t(t);
    yagl_transport_get_in_arg(t, (void **) &vkResetDescriptorPool_ret);
    *vkResetDescriptorPool_ret = yagl_host_vkResetDescriptorPool(descriptorPool, flags);
}

/*
 * vkAllocateDescriptorSets, id = 74
 */

static void yagl_func_vkAllocateDescriptorSets(struct yagl_transport *t)
{
    const VkDescriptorSetAllocateInfo *pAllocateInfo;
    const yagl_vk_object_name *set_names;
    VkDescriptorSetAllocateInfo *tmp_pAllocateInfo;
    VkDescriptorSetLayout *tmp_pAllocateInfo_pSetLayouts;
    size_t i0 = 0;
    VkResult *vkAllocateDescriptorSets_ret;

    tmp_pAllocateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkDescriptorSetAllocateInfo), 1);
    tmp_pAllocateInfo->sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    tmp_pAllocateInfo->pNext = NULL;
    tmp_pAllocateInfo->descriptorPool = YAGL_VK_GET_HANDLE_NODISP(VkDescriptorPool, yagl_transport_get_out_vk_object(t));
    tmp_pAllocateInfo->descriptorSetCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pAllocateInfo_pSetLayouts = yagl_transport_get_tmp_buff(t, sizeof(VkDescriptorSetLayout), tmp_pAllocateInfo->descriptorSetCount);

    for (i0 = 0; i0 < tmp_pAllocateInfo->descriptorSetCount; ++i0) {
        tmp_pAllocateInfo_pSetLayouts[i0] = YAGL_VK_GET_HANDLE_NODISP(VkDescriptorSetLayout, yagl_transport_get_out_vk_object(t));
    }
    tmp_pAllocateInfo->pSetLayouts = (VkDescriptorSetLayout *) tmp_pAllocateInfo_pSetLayouts;
    pAllocateInfo = tmp_pAllocateInfo;
    yagl_transport_get_out_array(t, sizeof(yagl_vk_object_name), (const void **) &set_names, (int32_t *) &pAllocateInfo->descriptorSetCount);
    yagl_transport_get_in_arg(t, (void **) &vkAllocateDescriptorSets_ret);
    *vkAllocateDescriptorSets_ret = yagl_host_vkAllocateDescriptorSets(pAllocateInfo, set_names);
}

/*
 * vkUpdateDescriptorSets, id = 75
 */

static void yagl_func_vkUpdateDescriptorSets(struct yagl_transport *t)
{
    uint32_t descriptorWriteCount;
    const VkWriteDescriptorSet *pDescriptorWrites;
    uint32_t descriptorCopyCount;
    const VkCopyDescriptorSet *pDescriptorCopies;
    VkWriteDescriptorSet *tmp_pDescriptorWrites;
    VkDescriptorImageInfo *tmp_pDescriptorWrites_pImageInfo;
    VkDescriptorBufferInfo *tmp_pDescriptorWrites_pBufferInfo;
    VkBufferView *tmp_pDescriptorWrites_pTexelBufferView;
    VkCopyDescriptorSet *tmp_pDescriptorCopies;
    packed_VkDescriptorImageInfo *packed_pDescriptorWrites_pImageInfo;
    packed_VkDescriptorBufferInfo *packed_pDescriptorWrites_pBufferInfo;
    packed_VkCopyDescriptorSet *packed_pDescriptorCopies;
    size_t i0 = 0;
    descriptorWriteCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pDescriptorWrites = yagl_transport_get_tmp_buff(t, sizeof(VkWriteDescriptorSet), descriptorWriteCount);

    for (i0 = 0; i0 < descriptorWriteCount; ++i0) {
        size_t i1= 0;

        tmp_pDescriptorWrites[i0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        tmp_pDescriptorWrites[i0].pNext = NULL;
        tmp_pDescriptorWrites[i0].dstSet = YAGL_VK_GET_HANDLE_NODISP(VkDescriptorSet, yagl_transport_get_out_vk_object(t));
        tmp_pDescriptorWrites[i0].dstBinding = (uint32_t)yagl_transport_get_out_uint32_t(t);
        tmp_pDescriptorWrites[i0].dstArrayElement = (uint32_t)yagl_transport_get_out_uint32_t(t);
        tmp_pDescriptorWrites[i0].descriptorType = (VkDescriptorType)yagl_transport_get_out_uint32_t(t);
        tmp_pDescriptorWrites[i0].descriptorCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
        if (yagl_transport_get_out_uintptr_t(t)) {
            tmp_pDescriptorWrites_pImageInfo = yagl_transport_get_tmp_buff(t, sizeof(VkDescriptorImageInfo), tmp_pDescriptorWrites[i0].descriptorCount);
            yagl_transport_get_out_reserved(t, (const void **)&packed_pDescriptorWrites_pImageInfo, sizeof(packed_VkDescriptorImageInfo) * tmp_pDescriptorWrites[i0].descriptorCount);

            for (i1 = 0; i1 < tmp_pDescriptorWrites[i0].descriptorCount; ++i1) {
                yagl_unpack_VkDescriptorImageInfo(&tmp_pDescriptorWrites_pImageInfo[i1], &packed_pDescriptorWrites_pImageInfo[i1]);
            }
            tmp_pDescriptorWrites[i0].pImageInfo = (const VkDescriptorImageInfo *)tmp_pDescriptorWrites_pImageInfo;
        } else {
            tmp_pDescriptorWrites[i0].pImageInfo = NULL;
        }
        if (yagl_transport_get_out_uintptr_t(t)) {
            tmp_pDescriptorWrites_pBufferInfo = yagl_transport_get_tmp_buff(t, sizeof(VkDescriptorBufferInfo), tmp_pDescriptorWrites[i0].descriptorCount);
            yagl_transport_get_out_reserved(t, (const void **)&packed_pDescriptorWrites_pBufferInfo, sizeof(packed_VkDescriptorBufferInfo) * tmp_pDescriptorWrites[i0].descriptorCount);

            for (i1 = 0; i1 < tmp_pDescriptorWrites[i0].descriptorCount; ++i1) {
                yagl_unpack_VkDescriptorBufferInfo(&tmp_pDescriptorWrites_pBufferInfo[i1], &packed_pDescriptorWrites_pBufferInfo[i1]);
            }
            tmp_pDescriptorWrites[i0].pBufferInfo = (const VkDescriptorBufferInfo *)tmp_pDescriptorWrites_pBufferInfo;
        } else {
            tmp_pDescriptorWrites[i0].pBufferInfo = NULL;
        }
        if (yagl_transport_get_out_uintptr_t(t)) {
            tmp_pDescriptorWrites_pTexelBufferView = yagl_transport_get_tmp_buff(t, sizeof(VkBufferView), tmp_pDescriptorWrites[i0].descriptorCount);

            for (i1 = 0; i1 < tmp_pDescriptorWrites[i0].descriptorCount; ++i1) {
                tmp_pDescriptorWrites_pTexelBufferView[i1] = YAGL_VK_GET_HANDLE_NODISP(VkBufferView, yagl_transport_get_out_vk_object(t));
            }
            tmp_pDescriptorWrites[i0].pTexelBufferView = (VkBufferView *) tmp_pDescriptorWrites_pTexelBufferView;
        } else {
            tmp_pDescriptorWrites[i0].pTexelBufferView = NULL;
        }
    }
    pDescriptorWrites = (VkWriteDescriptorSet *) tmp_pDescriptorWrites;
    descriptorCopyCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pDescriptorCopies = yagl_transport_get_tmp_buff(t, sizeof(VkCopyDescriptorSet), descriptorCopyCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pDescriptorCopies, sizeof(packed_VkCopyDescriptorSet) * descriptorCopyCount);

    for (i0 = 0; i0 < descriptorCopyCount; ++i0) {
        yagl_unpack_VkCopyDescriptorSet(&tmp_pDescriptorCopies[i0], &packed_pDescriptorCopies[i0]);
    }
    pDescriptorCopies = (const VkCopyDescriptorSet *)tmp_pDescriptorCopies;
    yagl_host_vkUpdateDescriptorSets(descriptorWriteCount, pDescriptorWrites, descriptorCopyCount, pDescriptorCopies);
}

/*
 * vkCreateFramebuffer, id = 76
 */

static void yagl_func_vkCreateFramebuffer(struct yagl_transport *t)
{
    yagl_vk_object_name framebuffer_name;
    const VkFramebufferCreateInfo *pCreateInfo;
    VkFramebufferCreateInfo *tmp_pCreateInfo;
    VkImageView *tmp_pCreateInfo_pAttachments;
    size_t i0 = 0;
    VkResult *vkCreateFramebuffer_ret;

    framebuffer_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkFramebufferCreateInfo), 1);
    tmp_pCreateInfo->sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    tmp_pCreateInfo->pNext = NULL;
    tmp_pCreateInfo->flags = (VkFramebufferCreateFlags)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->renderPass = YAGL_VK_GET_HANDLE_NODISP(VkRenderPass, yagl_transport_get_out_vk_object(t));
    tmp_pCreateInfo->attachmentCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo_pAttachments = yagl_transport_get_tmp_buff(t, sizeof(VkImageView), tmp_pCreateInfo->attachmentCount);

    for (i0 = 0; i0 < tmp_pCreateInfo->attachmentCount; ++i0) {
        tmp_pCreateInfo_pAttachments[i0] = YAGL_VK_GET_HANDLE_NODISP(VkImageView, yagl_transport_get_out_vk_object(t));
    }
    tmp_pCreateInfo->pAttachments = (VkImageView *) tmp_pCreateInfo_pAttachments;
    tmp_pCreateInfo->width = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->height = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->layers = (uint32_t)yagl_transport_get_out_uint32_t(t);
    pCreateInfo = tmp_pCreateInfo;
    yagl_transport_get_in_arg(t, (void **) &vkCreateFramebuffer_ret);
    *vkCreateFramebuffer_ret = yagl_host_vkCreateFramebuffer(framebuffer_name, pCreateInfo);
}

/*
 * vkCreateRenderPass, id = 77
 */

static void yagl_func_vkCreateRenderPass(struct yagl_transport *t)
{
    yagl_vk_object_name render_pass_name;
    const VkRenderPassCreateInfo *pCreateInfo;
    VkRenderPassCreateInfo *tmp_pCreateInfo;
    VkAttachmentDescription *tmp_pCreateInfo_pAttachments;
    VkSubpassDescription *tmp_pCreateInfo_pSubpasses;
    VkAttachmentReference *tmp_pCreateInfo_pSubpasses_pInputAttachments;
    VkAttachmentReference *tmp_pCreateInfo_pSubpasses_pColorAttachments;
    VkAttachmentReference *tmp_pCreateInfo_pSubpasses_pResolveAttachments;
    VkAttachmentReference *tmp_pCreateInfo_pSubpasses_pDepthStencilAttachment;
    VkSubpassDependency *tmp_pCreateInfo_pDependencies;
    packed_VkAttachmentDescription *packed_pCreateInfo_pAttachments;
    packed_VkAttachmentReference *packed_pCreateInfo_pSubpasses_pInputAttachments;
    packed_VkAttachmentReference *packed_pCreateInfo_pSubpasses_pColorAttachments;
    packed_VkAttachmentReference *packed_pCreateInfo_pSubpasses_pResolveAttachments;
    packed_VkAttachmentReference *packed_pCreateInfo_pSubpasses_pDepthStencilAttachment;
    packed_VkSubpassDependency *packed_pCreateInfo_pDependencies;
    size_t i0 = 0;
    VkResult *vkCreateRenderPass_ret;

    render_pass_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkRenderPassCreateInfo), 1);
    tmp_pCreateInfo->sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    tmp_pCreateInfo->pNext = NULL;
    tmp_pCreateInfo->flags = (VkRenderPassCreateFlags)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->attachmentCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo_pAttachments = yagl_transport_get_tmp_buff(t, sizeof(VkAttachmentDescription), tmp_pCreateInfo->attachmentCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfo_pAttachments, sizeof(packed_VkAttachmentDescription) * tmp_pCreateInfo->attachmentCount);

    for (i0 = 0; i0 < tmp_pCreateInfo->attachmentCount; ++i0) {
        yagl_unpack_VkAttachmentDescription(&tmp_pCreateInfo_pAttachments[i0], &packed_pCreateInfo_pAttachments[i0]);
    }
    tmp_pCreateInfo->pAttachments = (const VkAttachmentDescription *)tmp_pCreateInfo_pAttachments;
    tmp_pCreateInfo->subpassCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo_pSubpasses = yagl_transport_get_tmp_buff(t, sizeof(VkSubpassDescription), tmp_pCreateInfo->subpassCount);

    for (i0 = 0; i0 < tmp_pCreateInfo->subpassCount; ++i0) {
        size_t i1= 0;

        tmp_pCreateInfo_pSubpasses[i0].flags = (VkSubpassDescriptionFlags)yagl_transport_get_out_uint32_t(t);
        tmp_pCreateInfo_pSubpasses[i0].pipelineBindPoint = (VkPipelineBindPoint)yagl_transport_get_out_uint32_t(t);
        tmp_pCreateInfo_pSubpasses[i0].inputAttachmentCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
        tmp_pCreateInfo_pSubpasses_pInputAttachments = yagl_transport_get_tmp_buff(t, sizeof(VkAttachmentReference), tmp_pCreateInfo_pSubpasses[i0].inputAttachmentCount);
        yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfo_pSubpasses_pInputAttachments, sizeof(packed_VkAttachmentReference) * tmp_pCreateInfo_pSubpasses[i0].inputAttachmentCount);

        for (i1 = 0; i1 < tmp_pCreateInfo_pSubpasses[i0].inputAttachmentCount; ++i1) {
            yagl_unpack_VkAttachmentReference(&tmp_pCreateInfo_pSubpasses_pInputAttachments[i1], &packed_pCreateInfo_pSubpasses_pInputAttachments[i1]);
        }
        tmp_pCreateInfo_pSubpasses[i0].pInputAttachments = (const VkAttachmentReference *)tmp_pCreateInfo_pSubpasses_pInputAttachments;
        tmp_pCreateInfo_pSubpasses[i0].colorAttachmentCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
        tmp_pCreateInfo_pSubpasses_pColorAttachments = yagl_transport_get_tmp_buff(t, sizeof(VkAttachmentReference), tmp_pCreateInfo_pSubpasses[i0].colorAttachmentCount);
        yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfo_pSubpasses_pColorAttachments, sizeof(packed_VkAttachmentReference) * tmp_pCreateInfo_pSubpasses[i0].colorAttachmentCount);

        for (i1 = 0; i1 < tmp_pCreateInfo_pSubpasses[i0].colorAttachmentCount; ++i1) {
            yagl_unpack_VkAttachmentReference(&tmp_pCreateInfo_pSubpasses_pColorAttachments[i1], &packed_pCreateInfo_pSubpasses_pColorAttachments[i1]);
        }
        tmp_pCreateInfo_pSubpasses[i0].pColorAttachments = (const VkAttachmentReference *)tmp_pCreateInfo_pSubpasses_pColorAttachments;
        if (yagl_transport_get_out_uintptr_t(t)) {
            tmp_pCreateInfo_pSubpasses_pResolveAttachments = yagl_transport_get_tmp_buff(t, sizeof(VkAttachmentReference), tmp_pCreateInfo_pSubpasses[i0].colorAttachmentCount);
            yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfo_pSubpasses_pResolveAttachments, sizeof(packed_VkAttachmentReference) * tmp_pCreateInfo_pSubpasses[i0].colorAttachmentCount);

            for (i1 = 0; i1 < tmp_pCreateInfo_pSubpasses[i0].colorAttachmentCount; ++i1) {
                yagl_unpack_VkAttachmentReference(&tmp_pCreateInfo_pSubpasses_pResolveAttachments[i1], &packed_pCreateInfo_pSubpasses_pResolveAttachments[i1]);
            }
            tmp_pCreateInfo_pSubpasses[i0].pResolveAttachments = (const VkAttachmentReference *)tmp_pCreateInfo_pSubpasses_pResolveAttachments;
        } else {
            tmp_pCreateInfo_pSubpasses[i0].pResolveAttachments = NULL;
        }
        if (yagl_transport_get_out_uintptr_t(t)) {
            tmp_pCreateInfo_pSubpasses_pDepthStencilAttachment = yagl_transport_get_tmp_buff(t, sizeof(VkAttachmentReference), 1);
            yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfo_pSubpasses_pDepthStencilAttachment, sizeof(packed_VkAttachmentReference) * 1);
            yagl_unpack_VkAttachmentReference(tmp_pCreateInfo_pSubpasses_pDepthStencilAttachment, packed_pCreateInfo_pSubpasses_pDepthStencilAttachment);
            tmp_pCreateInfo_pSubpasses[i0].pDepthStencilAttachment = (const VkAttachmentReference *)tmp_pCreateInfo_pSubpasses_pDepthStencilAttachment;
        } else {
            tmp_pCreateInfo_pSubpasses[i0].pDepthStencilAttachment = NULL;
        }
        tmp_pCreateInfo_pSubpasses[i0].preserveAttachmentCount = 0;
        yagl_transport_get_out_array(t, sizeof(uint32_t), (const void **) &tmp_pCreateInfo_pSubpasses[i0].pPreserveAttachments, (int32_t *) &tmp_pCreateInfo_pSubpasses[i0].preserveAttachmentCount);
    }
    tmp_pCreateInfo->pSubpasses = (VkSubpassDescription *) tmp_pCreateInfo_pSubpasses;
    tmp_pCreateInfo->dependencyCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo_pDependencies = yagl_transport_get_tmp_buff(t, sizeof(VkSubpassDependency), tmp_pCreateInfo->dependencyCount);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfo_pDependencies, sizeof(packed_VkSubpassDependency) * tmp_pCreateInfo->dependencyCount);

    for (i0 = 0; i0 < tmp_pCreateInfo->dependencyCount; ++i0) {
        yagl_unpack_VkSubpassDependency(&tmp_pCreateInfo_pDependencies[i0], &packed_pCreateInfo_pDependencies[i0]);
    }
    tmp_pCreateInfo->pDependencies = (const VkSubpassDependency *)tmp_pCreateInfo_pDependencies;
    pCreateInfo = tmp_pCreateInfo;
    yagl_transport_get_in_arg(t, (void **) &vkCreateRenderPass_ret);
    *vkCreateRenderPass_ret = yagl_host_vkCreateRenderPass(render_pass_name, pCreateInfo);
}

/*
 * vkGetRenderAreaGranularity, id = 78
 */

static void yagl_func_vkGetRenderAreaGranularity(struct yagl_transport *t)
{
    VkRenderPass renderPass;
    VkExtent2D *pGranularity;
    VkExtent2D tmp_pGranularity;
    packed_VkExtent2D *packed_pGranularity;
    renderPass = YAGL_VK_GET_HANDLE_NODISP(VkRenderPass, yagl_transport_get_out_vk_object(t));
    pGranularity = &tmp_pGranularity;
    yagl_transport_get_in_struct(t, (void **) &packed_pGranularity, sizeof(packed_VkExtent2D));
    yagl_host_vkGetRenderAreaGranularity(renderPass, pGranularity);
    yagl_pack_VkExtent2D(packed_pGranularity, pGranularity);
}

/*
 * vkGetPhysicalDeviceMemoryProperties, id = 79
 */

static void yagl_func_vkGetPhysicalDeviceMemoryProperties(struct yagl_transport *t)
{
    VkPhysicalDeviceMemoryProperties *pMemoryProperties;
    VkPhysicalDeviceMemoryProperties tmp_pMemoryProperties;
    packed_VkPhysicalDeviceMemoryProperties *packed_pMemoryProperties;
    pMemoryProperties = &tmp_pMemoryProperties;
    yagl_transport_get_in_struct(t, (void **) &packed_pMemoryProperties, sizeof(packed_VkPhysicalDeviceMemoryProperties));
    yagl_host_vkGetPhysicalDeviceMemoryProperties(pMemoryProperties);
    yagl_pack_VkPhysicalDeviceMemoryProperties(packed_pMemoryProperties, pMemoryProperties);
}

/*
 * vkAllocateMemory, id = 80
 */

static void yagl_func_vkAllocateMemory(struct yagl_transport *t)
{
    yagl_vk_object_name name;
    const VkMemoryAllocateInfo *pAllocateInfo;
    VkMemoryAllocateInfo *tmp_pAllocateInfo;
    packed_VkMemoryAllocateInfo *packed_pAllocateInfo;
    VkResult *vkAllocateMemory_ret;

    name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    tmp_pAllocateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkMemoryAllocateInfo), 1);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pAllocateInfo, sizeof(packed_VkMemoryAllocateInfo) * 1);
    yagl_unpack_VkMemoryAllocateInfo(tmp_pAllocateInfo, packed_pAllocateInfo);
    pAllocateInfo = (const VkMemoryAllocateInfo *)tmp_pAllocateInfo;
    yagl_transport_get_in_arg(t, (void **) &vkAllocateMemory_ret);
    *vkAllocateMemory_ret = yagl_host_vkAllocateMemory(name, pAllocateInfo);
}

/*
 * vkFlushMappedMemoryRanges, id = 81
 */

static void yagl_func_vkFlushMappedMemoryRanges(struct yagl_transport *t)
{
    VkDeviceMemory memory;
    uint32_t memoryRangeCount;
    const VkDeviceSize *pMemoryRanges;
    VkDeviceSize memorySize;
    const void *pMemory;
    VkResult *vkFlushMappedMemoryRanges_ret;

    memory = YAGL_VK_GET_HANDLE_NODISP(VkDeviceMemory, yagl_transport_get_out_vk_object(t));
    memoryRangeCount = 0;
    yagl_transport_get_out_array(t, sizeof(VkDeviceSize), (const void **) &pMemoryRanges, (int32_t *) &memoryRangeCount);
    memorySize = 0;
    yagl_transport_get_out_array(t, 1, (const void **) &pMemory, (int32_t *) &memorySize);
    yagl_transport_get_in_arg(t, (void **) &vkFlushMappedMemoryRanges_ret);
    *vkFlushMappedMemoryRanges_ret = yagl_host_vkFlushMappedMemoryRanges(memory, memoryRangeCount, pMemoryRanges, memorySize, pMemory);
}

/*
 * vkInvalidateMappedMemoryRanges, id = 82
 */

static void yagl_func_vkInvalidateMappedMemoryRanges(struct yagl_transport *t)
{
    VkDeviceMemory memory;
    uint32_t memoryRangeCount;
    const VkDeviceSize *pMemoryRanges;
    VkDeviceSize memorySize;
    void *pMemory;
    int32_t *memorySize_ptr;
    VkResult *vkInvalidateMappedMemoryRanges_ret;

    memory = YAGL_VK_GET_HANDLE_NODISP(VkDeviceMemory, yagl_transport_get_out_vk_object(t));
    memoryRangeCount = 0;
    yagl_transport_get_out_array(t, sizeof(VkDeviceSize), (const void **) &pMemoryRanges, (int32_t *) &memoryRangeCount);
    yagl_transport_get_in_array(t, 1, (void **) &pMemory, NULL, (int32_t **)&memorySize_ptr);
    memorySize = *memorySize_ptr;
    yagl_transport_get_in_arg(t, (void **) &vkInvalidateMappedMemoryRanges_ret);
    *vkInvalidateMappedMemoryRanges_ret = yagl_host_vkInvalidateMappedMemoryRanges(memory, memoryRangeCount, pMemoryRanges, memorySize, pMemory);
}

/*
 * vkGetImageMemoryRequirements, id = 83
 */

static void yagl_func_vkGetImageMemoryRequirements(struct yagl_transport *t)
{
    VkImage image;
    VkMemoryRequirements *pMemoryRequirements;
    VkMemoryRequirements tmp_pMemoryRequirements;
    packed_VkMemoryRequirements *packed_pMemoryRequirements;
    image = YAGL_VK_GET_HANDLE_NODISP(VkImage, yagl_transport_get_out_vk_object(t));
    pMemoryRequirements = &tmp_pMemoryRequirements;
    yagl_transport_get_in_struct(t, (void **) &packed_pMemoryRequirements, sizeof(packed_VkMemoryRequirements));
    yagl_host_vkGetImageMemoryRequirements(image, pMemoryRequirements);
    yagl_pack_VkMemoryRequirements(packed_pMemoryRequirements, pMemoryRequirements);
}

/*
 * vkGetBufferMemoryRequirements, id = 84
 */

static void yagl_func_vkGetBufferMemoryRequirements(struct yagl_transport *t)
{
    VkBuffer buffer;
    VkMemoryRequirements *pMemoryRequirements;
    VkMemoryRequirements tmp_pMemoryRequirements;
    packed_VkMemoryRequirements *packed_pMemoryRequirements;
    buffer = YAGL_VK_GET_HANDLE_NODISP(VkBuffer, yagl_transport_get_out_vk_object(t));
    pMemoryRequirements = &tmp_pMemoryRequirements;
    yagl_transport_get_in_struct(t, (void **) &packed_pMemoryRequirements, sizeof(packed_VkMemoryRequirements));
    yagl_host_vkGetBufferMemoryRequirements(buffer, pMemoryRequirements);
    yagl_pack_VkMemoryRequirements(packed_pMemoryRequirements, pMemoryRequirements);
}

/*
 * vkQueueSubmit, id = 85
 */

static void yagl_func_vkQueueSubmit(struct yagl_transport *t)
{
    uint32_t submitCount;
    const VkSubmitInfo *pSubmits;
    VkFence fence;
    VkSubmitInfo *tmp_pSubmits;
    VkSemaphore *tmp_pSubmits_pWaitSemaphores;
    VkCommandBuffer *tmp_pSubmits_pCommandBuffers;
    VkSemaphore *tmp_pSubmits_pSignalSemaphores;
    size_t i0 = 0;
    VkResult *vkQueueSubmit_ret;

    submitCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pSubmits = yagl_transport_get_tmp_buff(t, sizeof(VkSubmitInfo), submitCount);

    for (i0 = 0; i0 < submitCount; ++i0) {
        size_t i1= 0;

        tmp_pSubmits[i0].sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        tmp_pSubmits[i0].pNext = NULL;
        tmp_pSubmits[i0].waitSemaphoreCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
        tmp_pSubmits_pWaitSemaphores = yagl_transport_get_tmp_buff(t, sizeof(VkSemaphore), tmp_pSubmits[i0].waitSemaphoreCount);

        for (i1 = 0; i1 < tmp_pSubmits[i0].waitSemaphoreCount; ++i1) {
            tmp_pSubmits_pWaitSemaphores[i1] = YAGL_VK_GET_HANDLE_NODISP(VkSemaphore, yagl_transport_get_out_vk_object(t));
        }
        tmp_pSubmits[i0].pWaitSemaphores = (VkSemaphore *) tmp_pSubmits_pWaitSemaphores;
        yagl_transport_get_out_array(t, sizeof(VkPipelineStageFlags), (const void **) &tmp_pSubmits[i0].pWaitDstStageMask, (int32_t *) &tmp_pSubmits[i0].waitSemaphoreCount);
        tmp_pSubmits[i0].commandBufferCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
        tmp_pSubmits_pCommandBuffers = yagl_transport_get_tmp_buff(t, sizeof(VkCommandBuffer), tmp_pSubmits[i0].commandBufferCount);

        for (i1 = 0; i1 < tmp_pSubmits[i0].commandBufferCount; ++i1) {
            tmp_pSubmits_pCommandBuffers[i1] = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
        }
        tmp_pSubmits[i0].pCommandBuffers = (VkCommandBuffer *) tmp_pSubmits_pCommandBuffers;
        tmp_pSubmits[i0].signalSemaphoreCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
        tmp_pSubmits_pSignalSemaphores = yagl_transport_get_tmp_buff(t, sizeof(VkSemaphore), tmp_pSubmits[i0].signalSemaphoreCount);

        for (i1 = 0; i1 < tmp_pSubmits[i0].signalSemaphoreCount; ++i1) {
            tmp_pSubmits_pSignalSemaphores[i1] = YAGL_VK_GET_HANDLE_NODISP(VkSemaphore, yagl_transport_get_out_vk_object(t));
        }
        tmp_pSubmits[i0].pSignalSemaphores = (VkSemaphore *) tmp_pSubmits_pSignalSemaphores;
    }
    pSubmits = (VkSubmitInfo *) tmp_pSubmits;
    fence = YAGL_VK_GET_HANDLE_NODISP(VkFence, yagl_transport_get_out_vk_object(t));
    yagl_transport_get_in_arg(t, (void **) &vkQueueSubmit_ret);
    *vkQueueSubmit_ret = yagl_host_vkQueueSubmit(submitCount, pSubmits, fence);
}

/*
 * vkQueueWaitIdle, id = 86
 */

static void yagl_func_vkQueueWaitIdle(struct yagl_transport *t)
{
    VkResult *vkQueueWaitIdle_ret;

    yagl_transport_get_in_arg(t, (void **) &vkQueueWaitIdle_ret);
    *vkQueueWaitIdle_ret = yagl_host_vkQueueWaitIdle();
}

/*
 * vkCreateFence, id = 87
 */

static void yagl_func_vkCreateFence(struct yagl_transport *t)
{
    yagl_vk_object_name fence_name;
    const VkFenceCreateInfo *pCreateInfo;
    VkFenceCreateInfo *tmp_pCreateInfo;
    packed_VkFenceCreateInfo *packed_pCreateInfo;
    VkResult *vkCreateFence_ret;

    fence_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkFenceCreateInfo), 1);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfo, sizeof(packed_VkFenceCreateInfo) * 1);
    yagl_unpack_VkFenceCreateInfo(tmp_pCreateInfo, packed_pCreateInfo);
    pCreateInfo = (const VkFenceCreateInfo *)tmp_pCreateInfo;
    yagl_transport_get_in_arg(t, (void **) &vkCreateFence_ret);
    *vkCreateFence_ret = yagl_host_vkCreateFence(fence_name, pCreateInfo);
}

/*
 * vkResetFences, id = 88
 */

static void yagl_func_vkResetFences(struct yagl_transport *t)
{
    uint32_t fenceCount;
    const VkFence *pFences;
    VkFence *tmp_pFences;
    size_t i0 = 0;
    VkResult *vkResetFences_ret;

    fenceCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pFences = yagl_transport_get_tmp_buff(t, sizeof(VkFence), fenceCount);

    for (i0 = 0; i0 < fenceCount; ++i0) {
        tmp_pFences[i0] = YAGL_VK_GET_HANDLE_NODISP(VkFence, yagl_transport_get_out_vk_object(t));
    }
    pFences = (VkFence *) tmp_pFences;
    yagl_transport_get_in_arg(t, (void **) &vkResetFences_ret);
    *vkResetFences_ret = yagl_host_vkResetFences(fenceCount, pFences);
}

/*
 * vkWaitForFences, id = 89
 */

static void yagl_func_vkWaitForFences(struct yagl_transport *t)
{
    uint32_t fenceCount;
    const VkFence *pFences;
    VkBool32 waitAll;
    uint64_t timeout;
    VkFence *tmp_pFences;
    size_t i0 = 0;
    VkResult *vkWaitForFences_ret;

    fenceCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pFences = yagl_transport_get_tmp_buff(t, sizeof(VkFence), fenceCount);

    for (i0 = 0; i0 < fenceCount; ++i0) {
        tmp_pFences[i0] = YAGL_VK_GET_HANDLE_NODISP(VkFence, yagl_transport_get_out_vk_object(t));
    }
    pFences = (VkFence *) tmp_pFences;
    waitAll = (VkBool32)yagl_transport_get_out_uint32_t(t);
    timeout = (uint64_t)yagl_transport_get_out_uint64_t(t);
    yagl_transport_get_in_arg(t, (void **) &vkWaitForFences_ret);
    *vkWaitForFences_ret = yagl_host_vkWaitForFences(fenceCount, pFences, waitAll, timeout);
}

/*
 * vkCreateCommandPool, id = 90
 */

static void yagl_func_vkCreateCommandPool(struct yagl_transport *t)
{
    yagl_vk_object_name pool_name;
    const VkCommandPoolCreateInfo *pCreateInfo;
    VkCommandPoolCreateInfo *tmp_pCreateInfo;
    packed_VkCommandPoolCreateInfo *packed_pCreateInfo;
    VkResult *vkCreateCommandPool_ret;

    pool_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkCommandPoolCreateInfo), 1);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfo, sizeof(packed_VkCommandPoolCreateInfo) * 1);
    yagl_unpack_VkCommandPoolCreateInfo(tmp_pCreateInfo, packed_pCreateInfo);
    pCreateInfo = (const VkCommandPoolCreateInfo *)tmp_pCreateInfo;
    yagl_transport_get_in_arg(t, (void **) &vkCreateCommandPool_ret);
    *vkCreateCommandPool_ret = yagl_host_vkCreateCommandPool(pool_name, pCreateInfo);
}

/*
 * vkResetCommandPool, id = 91
 */

static void yagl_func_vkResetCommandPool(struct yagl_transport *t)
{
    VkCommandPool commandPool;
    VkCommandPoolResetFlags flags;
    VkResult *vkResetCommandPool_ret;

    commandPool = YAGL_VK_GET_HANDLE_NODISP(VkCommandPool, yagl_transport_get_out_vk_object(t));
    flags = (VkCommandPoolResetFlags)yagl_transport_get_out_uint32_t(t);
    yagl_transport_get_in_arg(t, (void **) &vkResetCommandPool_ret);
    *vkResetCommandPool_ret = yagl_host_vkResetCommandPool(commandPool, flags);
}

/*
 * vkAllocateCommandBuffers, id = 92
 */

static void yagl_func_vkAllocateCommandBuffers(struct yagl_transport *t)
{
    const VkCommandBufferAllocateInfo *pAllocateInfo;
    const yagl_vk_object_name *cmd_names;
    VkCommandBufferAllocateInfo *tmp_pAllocateInfo;
    packed_VkCommandBufferAllocateInfo *packed_pAllocateInfo;
    VkResult *vkAllocateCommandBuffers_ret;

    tmp_pAllocateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkCommandBufferAllocateInfo), 1);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pAllocateInfo, sizeof(packed_VkCommandBufferAllocateInfo) * 1);
    yagl_unpack_VkCommandBufferAllocateInfo(tmp_pAllocateInfo, packed_pAllocateInfo);
    pAllocateInfo = (const VkCommandBufferAllocateInfo *)tmp_pAllocateInfo;
    yagl_transport_get_out_array(t, sizeof(yagl_vk_object_name), (const void **) &cmd_names, (int32_t *) &pAllocateInfo->commandBufferCount);
    yagl_transport_get_in_arg(t, (void **) &vkAllocateCommandBuffers_ret);
    *vkAllocateCommandBuffers_ret = yagl_host_vkAllocateCommandBuffers(pAllocateInfo, cmd_names);
}

/*
 * vkBeginCommandBuffer, id = 93
 */

static void yagl_func_vkBeginCommandBuffer(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    const VkCommandBufferBeginInfo *pBeginInfo;
    VkCommandBufferBeginInfo *tmp_pBeginInfo;
    VkCommandBufferInheritanceInfo *tmp_pBeginInfo_pInheritanceInfo;
    packed_VkCommandBufferInheritanceInfo *packed_pBeginInfo_pInheritanceInfo;
    VkResult *vkBeginCommandBuffer_ret;

    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    tmp_pBeginInfo = yagl_transport_get_tmp_buff(t, sizeof(VkCommandBufferBeginInfo), 1);
    tmp_pBeginInfo->sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    tmp_pBeginInfo->pNext = NULL;
    tmp_pBeginInfo->flags = (VkCommandBufferUsageFlags)yagl_transport_get_out_uint32_t(t);
    if (yagl_transport_get_out_uintptr_t(t)) {
        tmp_pBeginInfo_pInheritanceInfo = yagl_transport_get_tmp_buff(t, sizeof(VkCommandBufferInheritanceInfo), 1);
        yagl_transport_get_out_reserved(t, (const void **)&packed_pBeginInfo_pInheritanceInfo, sizeof(packed_VkCommandBufferInheritanceInfo) * 1);
        yagl_unpack_VkCommandBufferInheritanceInfo(tmp_pBeginInfo_pInheritanceInfo, packed_pBeginInfo_pInheritanceInfo);
        tmp_pBeginInfo->pInheritanceInfo = (const VkCommandBufferInheritanceInfo *)tmp_pBeginInfo_pInheritanceInfo;
    } else {
        tmp_pBeginInfo->pInheritanceInfo = NULL;
    }
    pBeginInfo = tmp_pBeginInfo;
    yagl_transport_get_in_arg(t, (void **) &vkBeginCommandBuffer_ret);
    *vkBeginCommandBuffer_ret = yagl_host_vkBeginCommandBuffer(commandBuffer, pBeginInfo);
}

/*
 * vkEndCommandBuffer, id = 94
 */

static void yagl_func_vkEndCommandBuffer(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkResult *vkEndCommandBuffer_ret;

    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    yagl_transport_get_in_arg(t, (void **) &vkEndCommandBuffer_ret);
    *vkEndCommandBuffer_ret = yagl_host_vkEndCommandBuffer(commandBuffer);
}

/*
 * vkResetCommandBuffer, id = 95
 */

static void yagl_func_vkResetCommandBuffer(struct yagl_transport *t)
{
    VkCommandBuffer commandBuffer;
    VkCommandBufferResetFlags flags;
    VkResult *vkResetCommandBuffer_ret;

    commandBuffer = YAGL_VK_GET_HANDLE(VkCommandBuffer, yagl_transport_get_out_vk_object(t));
    flags = (VkCommandBufferResetFlags)yagl_transport_get_out_uint32_t(t);
    yagl_transport_get_in_arg(t, (void **) &vkResetCommandBuffer_ret);
    *vkResetCommandBuffer_ret = yagl_host_vkResetCommandBuffer(commandBuffer, flags);
}

/*
 * vkCreatePresentableImageYAGL, id = 96
 */

static void yagl_func_vkCreatePresentableImageYAGL(struct yagl_transport *t)
{
    yagl_vk_object_name image_name;
    const VkImageCreateInfo *pCreateInfo;
    yagl_winsys_id surface_id;
    VkImageCreateInfo *tmp_pCreateInfo;
    packed_VkExtent3D *packed_pCreateInfo_extent;
    VkResult *vkCreatePresentableImageYAGL_ret;

    image_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo = yagl_transport_get_tmp_buff(t, sizeof(VkImageCreateInfo), 1);
    tmp_pCreateInfo->sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    tmp_pCreateInfo->pNext = NULL;
    tmp_pCreateInfo->flags = (VkImageCreateFlags)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->imageType = (VkImageType)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->format = (VkFormat)yagl_transport_get_out_uint32_t(t);
    yagl_transport_get_out_reserved(t, (const void **)&packed_pCreateInfo_extent, sizeof(packed_VkExtent3D) * 1);
    yagl_unpack_VkExtent3D(&tmp_pCreateInfo->extent, packed_pCreateInfo_extent);
    tmp_pCreateInfo->mipLevels = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->arrayLayers = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->samples = (VkSampleCountFlagBits)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->tiling = (VkImageTiling)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->usage = (VkImageUsageFlags)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->sharingMode = (VkSharingMode)yagl_transport_get_out_uint32_t(t);
    tmp_pCreateInfo->queueFamilyIndexCount = 0;
    yagl_transport_get_out_array(t, sizeof(uint32_t), (const void **) &tmp_pCreateInfo->pQueueFamilyIndices, (int32_t *) &tmp_pCreateInfo->queueFamilyIndexCount);
    tmp_pCreateInfo->initialLayout = (VkImageLayout)yagl_transport_get_out_uint32_t(t);
    pCreateInfo = tmp_pCreateInfo;
    surface_id = (yagl_winsys_id)yagl_transport_get_out_uint32_t(t);
    yagl_transport_get_in_arg(t, (void **) &vkCreatePresentableImageYAGL_ret);
    *vkCreatePresentableImageYAGL_ret = yagl_host_vkCreatePresentableImageYAGL(image_name, pCreateInfo, surface_id);
}

/*
 * vkAcquireNextImageYAGL, id = 97
 */

static void yagl_func_vkAcquireNextImageYAGL(struct yagl_transport *t)
{
    yagl_vk_object_name image_name;
    VkSemaphore semaphore;
    VkFence fence;
    VkResult *vkAcquireNextImageYAGL_ret;

    image_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    semaphore = YAGL_VK_GET_HANDLE_NODISP(VkSemaphore, yagl_transport_get_out_vk_object(t));
    fence = YAGL_VK_GET_HANDLE_NODISP(VkFence, yagl_transport_get_out_vk_object(t));
    yagl_transport_get_in_arg(t, (void **) &vkAcquireNextImageYAGL_ret);
    *vkAcquireNextImageYAGL_ret = yagl_host_vkAcquireNextImageYAGL(image_name, semaphore, fence);
}

/*
 * vkQueuePresentYAGL, id = 98
 */

static void yagl_func_vkQueuePresentYAGL(struct yagl_transport *t)
{
    uint32_t waitSemaphoreCount;
    const VkSemaphore *pWaitSemaphores;
    yagl_vk_object_name image_name;
    VkSemaphore *tmp_pWaitSemaphores;
    size_t i0 = 0;
    VkResult *vkQueuePresentYAGL_ret;

    waitSemaphoreCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pWaitSemaphores = yagl_transport_get_tmp_buff(t, sizeof(VkSemaphore), waitSemaphoreCount);

    for (i0 = 0; i0 < waitSemaphoreCount; ++i0) {
        tmp_pWaitSemaphores[i0] = YAGL_VK_GET_HANDLE_NODISP(VkSemaphore, yagl_transport_get_out_vk_object(t));
    }
    pWaitSemaphores = (VkSemaphore *) tmp_pWaitSemaphores;
    image_name = (yagl_vk_object_name)yagl_transport_get_out_uint32_t(t);
    yagl_transport_get_in_arg(t, (void **) &vkQueuePresentYAGL_ret);
    *vkQueuePresentYAGL_ret = yagl_host_vkQueuePresentYAGL(waitSemaphoreCount, pWaitSemaphores, image_name);
}

/*
 * vkGetImageSparseMemoryRequirements, id = 99
 */

static void yagl_func_vkGetImageSparseMemoryRequirements(struct yagl_transport *t)
{
    VkImage image;
    uint32_t *pSparseMemoryRequirementCount;
    VkSparseImageMemoryRequirements *pSparseMemoryRequirements;
    packed_VkSparseImageMemoryRequirements *packed_pSparseMemoryRequirements;
    size_t i0 = 0;
    image = YAGL_VK_GET_HANDLE_NODISP(VkImage, yagl_transport_get_out_vk_object(t));
    yagl_transport_get_in_array(t, sizeof(packed_VkSparseImageMemoryRequirements), (void **) &packed_pSparseMemoryRequirements, (int32_t *)NULL, (int32_t **) &pSparseMemoryRequirementCount);
    if (packed_pSparseMemoryRequirements) {
        pSparseMemoryRequirements = yagl_transport_get_tmp_buff(t, sizeof(VkSparseImageMemoryRequirements), *pSparseMemoryRequirementCount);
    } else {
        pSparseMemoryRequirements = NULL;
    }
    yagl_host_vkGetImageSparseMemoryRequirements(image, pSparseMemoryRequirementCount, pSparseMemoryRequirements);
    if (pSparseMemoryRequirements) {

        for (i0 = 0; i0 < *pSparseMemoryRequirementCount; ++i0) {
            yagl_pack_VkSparseImageMemoryRequirements(&packed_pSparseMemoryRequirements[i0], &pSparseMemoryRequirements[i0]);
        }
    }
}

/*
 * vkGetPhysicalDeviceSparseImageFormatProperties, id = 100
 */

static void yagl_func_vkGetPhysicalDeviceSparseImageFormatProperties(struct yagl_transport *t)
{
    VkPhysicalDevice physicalDevice;
    VkFormat format;
    VkImageType type;
    VkSampleCountFlagBits samples;
    VkImageUsageFlags usage;
    VkImageTiling tiling;
    uint32_t *pPropertyCount;
    VkSparseImageFormatProperties *pProperties;
    packed_VkSparseImageFormatProperties *packed_pProperties;
    size_t i0 = 0;
    physicalDevice = YAGL_VK_GET_HANDLE(VkPhysicalDevice, yagl_transport_get_out_vk_object(t));
    format = (VkFormat)yagl_transport_get_out_uint32_t(t);
    type = (VkImageType)yagl_transport_get_out_uint32_t(t);
    samples = (VkSampleCountFlagBits)yagl_transport_get_out_uint32_t(t);
    usage = (VkImageUsageFlags)yagl_transport_get_out_uint32_t(t);
    tiling = (VkImageTiling)yagl_transport_get_out_uint32_t(t);
    yagl_transport_get_in_array(t, sizeof(packed_VkSparseImageFormatProperties), (void **) &packed_pProperties, (int32_t *)NULL, (int32_t **) &pPropertyCount);
    if (packed_pProperties) {
        pProperties = yagl_transport_get_tmp_buff(t, sizeof(VkSparseImageFormatProperties), *pPropertyCount);
    } else {
        pProperties = NULL;
    }
    yagl_host_vkGetPhysicalDeviceSparseImageFormatProperties(physicalDevice, format, type, samples, usage, tiling, pPropertyCount, pProperties);
    if (pProperties) {

        for (i0 = 0; i0 < *pPropertyCount; ++i0) {
            yagl_pack_VkSparseImageFormatProperties(&packed_pProperties[i0], &pProperties[i0]);
        }
    }
}

/*
 * vkQueueBindSparse, id = 101
 */

static void yagl_func_vkQueueBindSparse(struct yagl_transport *t)
{
    uint32_t bindInfoCount;
    const VkBindSparseInfo *pBindInfo;
    VkFence fence;
    VkBindSparseInfo *tmp_pBindInfo;
    VkSemaphore *tmp_pBindInfo_pWaitSemaphores;
    VkSparseBufferMemoryBindInfo *tmp_pBindInfo_pBufferBinds;
    VkSparseMemoryBind *tmp_pBindInfo_pBufferBinds_pBinds;
    VkSparseImageOpaqueMemoryBindInfo *tmp_pBindInfo_pImageOpaqueBinds;
    VkSparseMemoryBind *tmp_pBindInfo_pImageOpaqueBinds_pBinds;
    VkSparseImageMemoryBindInfo *tmp_pBindInfo_pImageBinds;
    VkSparseImageMemoryBind *tmp_pBindInfo_pImageBinds_pBinds;
    VkSemaphore *tmp_pBindInfo_pSignalSemaphores;
    packed_VkSparseMemoryBind *packed_pBindInfo_pBufferBinds_pBinds;
    packed_VkSparseMemoryBind *packed_pBindInfo_pImageOpaqueBinds_pBinds;
    packed_VkSparseImageMemoryBind *packed_pBindInfo_pImageBinds_pBinds;
    size_t i0 = 0;
    VkResult *vkQueueBindSparse_ret;

    bindInfoCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
    tmp_pBindInfo = yagl_transport_get_tmp_buff(t, sizeof(VkBindSparseInfo), bindInfoCount);

    for (i0 = 0; i0 < bindInfoCount; ++i0) {
        size_t i1= 0;

        tmp_pBindInfo[i0].sType = VK_STRUCTURE_TYPE_BIND_SPARSE_INFO;
        tmp_pBindInfo[i0].pNext = NULL;
        tmp_pBindInfo[i0].waitSemaphoreCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
        tmp_pBindInfo_pWaitSemaphores = yagl_transport_get_tmp_buff(t, sizeof(VkSemaphore), tmp_pBindInfo[i0].waitSemaphoreCount);

        for (i1 = 0; i1 < tmp_pBindInfo[i0].waitSemaphoreCount; ++i1) {
            tmp_pBindInfo_pWaitSemaphores[i1] = YAGL_VK_GET_HANDLE_NODISP(VkSemaphore, yagl_transport_get_out_vk_object(t));
        }
        tmp_pBindInfo[i0].pWaitSemaphores = (VkSemaphore *) tmp_pBindInfo_pWaitSemaphores;
        tmp_pBindInfo[i0].bufferBindCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
        tmp_pBindInfo_pBufferBinds = yagl_transport_get_tmp_buff(t, sizeof(VkSparseBufferMemoryBindInfo), tmp_pBindInfo[i0].bufferBindCount);

        for (i1 = 0; i1 < tmp_pBindInfo[i0].bufferBindCount; ++i1) {
            size_t i2= 0;

            tmp_pBindInfo_pBufferBinds[i1].buffer = YAGL_VK_GET_HANDLE_NODISP(VkBuffer, yagl_transport_get_out_vk_object(t));
            tmp_pBindInfo_pBufferBinds[i1].bindCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
            tmp_pBindInfo_pBufferBinds_pBinds = yagl_transport_get_tmp_buff(t, sizeof(VkSparseMemoryBind), tmp_pBindInfo_pBufferBinds[i1].bindCount);
            yagl_transport_get_out_reserved(t, (const void **)&packed_pBindInfo_pBufferBinds_pBinds, sizeof(packed_VkSparseMemoryBind) * tmp_pBindInfo_pBufferBinds[i1].bindCount);

            for (i2 = 0; i2 < tmp_pBindInfo_pBufferBinds[i1].bindCount; ++i2) {
                yagl_unpack_VkSparseMemoryBind(&tmp_pBindInfo_pBufferBinds_pBinds[i2], &packed_pBindInfo_pBufferBinds_pBinds[i2]);
            }
            tmp_pBindInfo_pBufferBinds[i1].pBinds = (const VkSparseMemoryBind *)tmp_pBindInfo_pBufferBinds_pBinds;
        }
        tmp_pBindInfo[i0].pBufferBinds = (VkSparseBufferMemoryBindInfo *) tmp_pBindInfo_pBufferBinds;
        tmp_pBindInfo[i0].imageOpaqueBindCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
        tmp_pBindInfo_pImageOpaqueBinds = yagl_transport_get_tmp_buff(t, sizeof(VkSparseImageOpaqueMemoryBindInfo), tmp_pBindInfo[i0].imageOpaqueBindCount);

        for (i1 = 0; i1 < tmp_pBindInfo[i0].imageOpaqueBindCount; ++i1) {
            size_t i2= 0;

            tmp_pBindInfo_pImageOpaqueBinds[i1].image = YAGL_VK_GET_HANDLE_NODISP(VkImage, yagl_transport_get_out_vk_object(t));
            tmp_pBindInfo_pImageOpaqueBinds[i1].bindCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
            tmp_pBindInfo_pImageOpaqueBinds_pBinds = yagl_transport_get_tmp_buff(t, sizeof(VkSparseMemoryBind), tmp_pBindInfo_pImageOpaqueBinds[i1].bindCount);
            yagl_transport_get_out_reserved(t, (const void **)&packed_pBindInfo_pImageOpaqueBinds_pBinds, sizeof(packed_VkSparseMemoryBind) * tmp_pBindInfo_pImageOpaqueBinds[i1].bindCount);

            for (i2 = 0; i2 < tmp_pBindInfo_pImageOpaqueBinds[i1].bindCount; ++i2) {
                yagl_unpack_VkSparseMemoryBind(&tmp_pBindInfo_pImageOpaqueBinds_pBinds[i2], &packed_pBindInfo_pImageOpaqueBinds_pBinds[i2]);
            }
            tmp_pBindInfo_pImageOpaqueBinds[i1].pBinds = (const VkSparseMemoryBind *)tmp_pBindInfo_pImageOpaqueBinds_pBinds;
        }
        tmp_pBindInfo[i0].pImageOpaqueBinds = (VkSparseImageOpaqueMemoryBindInfo *) tmp_pBindInfo_pImageOpaqueBinds;
        tmp_pBindInfo[i0].imageBindCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
        tmp_pBindInfo_pImageBinds = yagl_transport_get_tmp_buff(t, sizeof(VkSparseImageMemoryBindInfo), tmp_pBindInfo[i0].imageBindCount);

        for (i1 = 0; i1 < tmp_pBindInfo[i0].imageBindCount; ++i1) {
            size_t i2= 0;

            tmp_pBindInfo_pImageBinds[i1].image = YAGL_VK_GET_HANDLE_NODISP(VkImage, yagl_transport_get_out_vk_object(t));
            tmp_pBindInfo_pImageBinds[i1].bindCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
            tmp_pBindInfo_pImageBinds_pBinds = yagl_transport_get_tmp_buff(t, sizeof(VkSparseImageMemoryBind), tmp_pBindInfo_pImageBinds[i1].bindCount);
            yagl_transport_get_out_reserved(t, (const void **)&packed_pBindInfo_pImageBinds_pBinds, sizeof(packed_VkSparseImageMemoryBind) * tmp_pBindInfo_pImageBinds[i1].bindCount);

            for (i2 = 0; i2 < tmp_pBindInfo_pImageBinds[i1].bindCount; ++i2) {
                yagl_unpack_VkSparseImageMemoryBind(&tmp_pBindInfo_pImageBinds_pBinds[i2], &packed_pBindInfo_pImageBinds_pBinds[i2]);
            }
            tmp_pBindInfo_pImageBinds[i1].pBinds = (const VkSparseImageMemoryBind *)tmp_pBindInfo_pImageBinds_pBinds;
        }
        tmp_pBindInfo[i0].pImageBinds = (VkSparseImageMemoryBindInfo *) tmp_pBindInfo_pImageBinds;
        tmp_pBindInfo[i0].signalSemaphoreCount = (uint32_t)yagl_transport_get_out_uint32_t(t);
        tmp_pBindInfo_pSignalSemaphores = yagl_transport_get_tmp_buff(t, sizeof(VkSemaphore), tmp_pBindInfo[i0].signalSemaphoreCount);

        for (i1 = 0; i1 < tmp_pBindInfo[i0].signalSemaphoreCount; ++i1) {
            tmp_pBindInfo_pSignalSemaphores[i1] = YAGL_VK_GET_HANDLE_NODISP(VkSemaphore, yagl_transport_get_out_vk_object(t));
        }
        tmp_pBindInfo[i0].pSignalSemaphores = (VkSemaphore *) tmp_pBindInfo_pSignalSemaphores;
    }
    pBindInfo = (VkBindSparseInfo *) tmp_pBindInfo;
    fence = YAGL_VK_GET_HANDLE_NODISP(VkFence, yagl_transport_get_out_vk_object(t));
    yagl_transport_get_in_arg(t, (void **) &vkQueueBindSparse_ret);
    *vkQueueBindSparse_ret = yagl_host_vkQueueBindSparse(bindInfoCount, pBindInfo, fence);
}

const uint32_t yagl_vk_api_num_funcs = 102;

yagl_api_func yagl_vk_api_funcs[] = {
    &yagl_func_vkGetPhysicalDeviceProperties,
    &yagl_func_vkGetPhysicalDeviceFeatures,
    &yagl_func_vkGetPhysicalDeviceFormatProperties,
    &yagl_func_vkGetPhysicalDeviceImageFormatProperties,
    &yagl_func_vkCmdBindPipeline,
    &yagl_func_vkCmdSetViewport,
    &yagl_func_vkCmdSetScissor,
    &yagl_func_vkCmdSetLineWidth,
    &yagl_func_vkCmdSetDepthBias,
    &yagl_func_vkCmdSetBlendConstants,
    &yagl_func_vkCmdSetDepthBounds,
    &yagl_func_vkCmdSetStencilCompareMask,
    &yagl_func_vkCmdSetStencilWriteMask,
    &yagl_func_vkCmdSetStencilReference,
    &yagl_func_vkCmdBindDescriptorSets,
    &yagl_func_vkCmdBindIndexBuffer,
    &yagl_func_vkCmdBindVertexBuffers,
    &yagl_func_vkCmdDraw,
    &yagl_func_vkCmdDrawIndexed,
    &yagl_func_vkCmdDrawIndirect,
    &yagl_func_vkCmdDrawIndexedIndirect,
    &yagl_func_vkCmdDispatch,
    &yagl_func_vkCmdDispatchIndirect,
    &yagl_func_vkCmdCopyBuffer,
    &yagl_func_vkCmdCopyImage,
    &yagl_func_vkCmdBlitImage,
    &yagl_func_vkCmdCopyBufferToImage,
    &yagl_func_vkCmdCopyImageToBuffer,
    &yagl_func_vkCmdUpdateBuffer,
    &yagl_func_vkCmdFillBuffer,
    &yagl_func_vkCmdClearColorImage,
    &yagl_func_vkCmdClearDepthStencilImage,
    &yagl_func_vkCmdClearAttachments,
    &yagl_func_vkCmdResolveImage,
    &yagl_func_vkCmdSetEvent,
    &yagl_func_vkCmdResetEvent,
    &yagl_func_vkCmdWaitEvents,
    &yagl_func_vkCmdPipelineBarrier,
    &yagl_func_vkCmdBeginQuery,
    &yagl_func_vkCmdEndQuery,
    &yagl_func_vkCmdResetQueryPool,
    &yagl_func_vkCmdWriteTimestamp,
    &yagl_func_vkCmdCopyQueryPoolResults,
    &yagl_func_vkCmdPushConstants,
    &yagl_func_vkCmdBeginRenderPass,
    &yagl_func_vkCmdNextSubpass,
    &yagl_func_vkCmdEndRenderPass,
    &yagl_func_vkCmdExecuteCommands,
    &yagl_func_vkDeleteObjects,
    &yagl_func_vkCreateBuffer,
    &yagl_func_vkBindBufferMemory,
    &yagl_func_vkCreateBufferView,
    &yagl_func_vkCreateImage,
    &yagl_func_vkBindImageMemory,
    &yagl_func_vkGetImageSubresourceLayout,
    &yagl_func_vkCreateImageView,
    &yagl_func_vkCreateSemaphore,
    &yagl_func_vkCreateEvent,
    &yagl_func_vkGetEventStatus,
    &yagl_func_vkSetEvent,
    &yagl_func_vkResetEvent,
    &yagl_func_vkCreateQueryPool,
    &yagl_func_vkGetQueryPoolResults,
    &yagl_func_vkCreateShaderModule,
    &yagl_func_vkCreatePipelineCache,
    &yagl_func_vkGetPipelineCacheData,
    &yagl_func_vkMergePipelineCaches,
    &yagl_func_vkCreateGraphicsPipelines,
    &yagl_func_vkCreateComputePipelines,
    &yagl_func_vkCreatePipelineLayout,
    &yagl_func_vkCreateSampler,
    &yagl_func_vkCreateDescriptorSetLayout,
    &yagl_func_vkCreateDescriptorPool,
    &yagl_func_vkResetDescriptorPool,
    &yagl_func_vkAllocateDescriptorSets,
    &yagl_func_vkUpdateDescriptorSets,
    &yagl_func_vkCreateFramebuffer,
    &yagl_func_vkCreateRenderPass,
    &yagl_func_vkGetRenderAreaGranularity,
    &yagl_func_vkGetPhysicalDeviceMemoryProperties,
    &yagl_func_vkAllocateMemory,
    &yagl_func_vkFlushMappedMemoryRanges,
    &yagl_func_vkInvalidateMappedMemoryRanges,
    &yagl_func_vkGetImageMemoryRequirements,
    &yagl_func_vkGetBufferMemoryRequirements,
    &yagl_func_vkQueueSubmit,
    &yagl_func_vkQueueWaitIdle,
    &yagl_func_vkCreateFence,
    &yagl_func_vkResetFences,
    &yagl_func_vkWaitForFences,
    &yagl_func_vkCreateCommandPool,
    &yagl_func_vkResetCommandPool,
    &yagl_func_vkAllocateCommandBuffers,
    &yagl_func_vkBeginCommandBuffer,
    &yagl_func_vkEndCommandBuffer,
    &yagl_func_vkResetCommandBuffer,
    &yagl_func_vkCreatePresentableImageYAGL,
    &yagl_func_vkAcquireNextImageYAGL,
    &yagl_func_vkQueuePresentYAGL,
    &yagl_func_vkGetImageSparseMemoryRequirements,
    &yagl_func_vkGetPhysicalDeviceSparseImageFormatProperties,
    &yagl_func_vkQueueBindSparse,
};
