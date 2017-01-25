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

#ifndef _QEMU_YAGL_VK_X_CALLS_H
#define _QEMU_YAGL_VK_X_CALLS_H

#define YAGL_VK_EXPORTED_FUNCS \
    X(GetInstanceProcAddr)

#define YAGL_VK_GLOBAL_FUNCS \
    X(EnumerateInstanceLayerProperties) \
    X(EnumerateInstanceExtensionProperties) \
    X(CreateInstance)

#define YAGL_VK_INSTANCE_FUNCS \
    X(DestroyInstance) \
    X(EnumeratePhysicalDevices) \
    X(GetPhysicalDeviceFeatures) \
    X(GetPhysicalDeviceFormatProperties) \
    X(GetPhysicalDeviceImageFormatProperties) \
    X(GetPhysicalDeviceProperties) \
    X(GetPhysicalDeviceQueueFamilyProperties) \
    X(GetPhysicalDeviceMemoryProperties) \
    X(GetPhysicalDeviceSparseImageFormatProperties) \
    X(CreateDevice) \
    X(GetDeviceProcAddr)

#define YAGL_VK_DEVICE_FUNCS \
    X(EnumerateDeviceExtensionProperties) \
    X(EnumerateDeviceLayerProperties) \
    X(DestroyDevice) \
    X(GetDeviceQueue) \
    X(QueueSubmit) \
    X(QueueWaitIdle) \
    X(DeviceWaitIdle) \
    X(AllocateMemory) \
    X(FreeMemory) \
    X(MapMemory) \
    X(UnmapMemory) \
    X(FlushMappedMemoryRanges) \
    X(InvalidateMappedMemoryRanges) \
    X(GetDeviceMemoryCommitment) \
    X(BindBufferMemory) \
    X(BindImageMemory) \
    X(GetBufferMemoryRequirements) \
    X(GetImageMemoryRequirements) \
    X(GetImageSparseMemoryRequirements) \
    X(QueueBindSparse) \
    X(CreateFence) \
    X(DestroyFence) \
    X(ResetFences) \
    X(GetFenceStatus) \
    X(WaitForFences) \
    X(CreateSemaphore) \
    X(DestroySemaphore) \
    X(CreateEvent) \
    X(DestroyEvent) \
    X(GetEventStatus) \
    X(SetEvent) \
    X(ResetEvent) \
    X(CreateQueryPool) \
    X(DestroyQueryPool) \
    X(GetQueryPoolResults) \
    X(CreateBuffer) \
    X(DestroyBuffer) \
    X(CreateBufferView) \
    X(DestroyBufferView) \
    X(CreateImage) \
    X(DestroyImage) \
    X(GetImageSubresourceLayout) \
    X(CreateImageView) \
    X(DestroyImageView) \
    X(CreateShaderModule) \
    X(DestroyShaderModule) \
    X(CreatePipelineCache) \
    X(DestroyPipelineCache) \
    X(GetPipelineCacheData) \
    X(MergePipelineCaches) \
    X(CreateGraphicsPipelines) \
    X(CreateComputePipelines) \
    X(DestroyPipeline) \
    X(CreatePipelineLayout) \
    X(DestroyPipelineLayout) \
    X(CreateSampler) \
    X(DestroySampler) \
    X(CreateDescriptorSetLayout) \
    X(DestroyDescriptorSetLayout) \
    X(CreateDescriptorPool) \
    X(DestroyDescriptorPool) \
    X(ResetDescriptorPool) \
    X(AllocateDescriptorSets) \
    X(FreeDescriptorSets) \
    X(UpdateDescriptorSets) \
    X(CreateFramebuffer) \
    X(DestroyFramebuffer) \
    X(CreateRenderPass) \
    X(DestroyRenderPass) \
    X(GetRenderAreaGranularity) \
    X(CreateCommandPool) \
    X(DestroyCommandPool) \
    X(ResetCommandPool) \
    X(AllocateCommandBuffers) \
    X(FreeCommandBuffers) \
    X(BeginCommandBuffer) \
    X(EndCommandBuffer) \
    X(ResetCommandBuffer) \
    X(CmdBindPipeline) \
    X(CmdSetViewport) \
    X(CmdSetScissor) \
    X(CmdSetLineWidth) \
    X(CmdSetDepthBias) \
    X(CmdSetBlendConstants) \
    X(CmdSetDepthBounds) \
    X(CmdSetStencilCompareMask) \
    X(CmdSetStencilWriteMask) \
    X(CmdSetStencilReference) \
    X(CmdBindDescriptorSets) \
    X(CmdBindIndexBuffer) \
    X(CmdBindVertexBuffers) \
    X(CmdDraw) \
    X(CmdDrawIndexed) \
    X(CmdDrawIndirect) \
    X(CmdDrawIndexedIndirect) \
    X(CmdDispatch) \
    X(CmdDispatchIndirect) \
    X(CmdCopyBuffer) \
    X(CmdCopyImage) \
    X(CmdBlitImage) \
    X(CmdCopyBufferToImage) \
    X(CmdCopyImageToBuffer) \
    X(CmdUpdateBuffer) \
    X(CmdFillBuffer) \
    X(CmdClearColorImage) \
    X(CmdClearDepthStencilImage) \
    X(CmdClearAttachments) \
    X(CmdResolveImage) \
    X(CmdSetEvent) \
    X(CmdResetEvent) \
    X(CmdWaitEvents) \
    X(CmdPipelineBarrier) \
    X(CmdBeginQuery) \
    X(CmdEndQuery) \
    X(CmdResetQueryPool) \
    X(CmdWriteTimestamp) \
    X(CmdCopyQueryPoolResults) \
    X(CmdPushConstants) \
    X(CmdBeginRenderPass) \
    X(CmdNextSubpass) \
    X(CmdEndRenderPass) \
    X(CmdExecuteCommands)

#define YAGL_VK_FUNCS \
    YAGL_VK_EXPORTED_FUNCS \
    YAGL_VK_GLOBAL_FUNCS \
    YAGL_VK_INSTANCE_FUNCS \
    YAGL_VK_DEVICE_FUNCS

#endif
