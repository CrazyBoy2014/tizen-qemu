#ifndef YAGL_VK_PACKED_TYPES_H
#define YAGL_VK_PACKED_TYPES_H

#include "vulkan/vulkan.h"

#pragma pack(push, 1)

typedef struct packed_VkAllocationCallbacks {
    uint64_t pUserData;
    uint64_t pfnAllocation;
    uint64_t pfnReallocation;
    uint64_t pfnFree;
    uint64_t pfnInternalAllocation;
    uint64_t pfnInternalFree;
} packed_VkAllocationCallbacks;

typedef struct packed_VkAttachmentDescription {
    VkAttachmentDescriptionFlags flags;
    VkFormat format;
    VkSampleCountFlagBits samples;
    VkAttachmentLoadOp loadOp;
    VkAttachmentStoreOp storeOp;
    VkAttachmentLoadOp stencilLoadOp;
    VkAttachmentStoreOp stencilStoreOp;
    VkImageLayout initialLayout;
    VkImageLayout finalLayout;
} packed_VkAttachmentDescription;

typedef struct packed_VkAttachmentReference {
    uint32_t attachment;
    VkImageLayout layout;
} packed_VkAttachmentReference;

typedef struct packed_VkBufferCopy {
    VkDeviceSize srcOffset;
    VkDeviceSize dstOffset;
    VkDeviceSize size;
} packed_VkBufferCopy;

typedef struct packed_VkImageSubresourceLayers {
    VkImageAspectFlags aspectMask;
    uint32_t mipLevel;
    uint32_t baseArrayLayer;
    uint32_t layerCount;
} packed_VkImageSubresourceLayers;

typedef struct packed_VkOffset3D {
    int32_t x;
    int32_t y;
    int32_t z;
} packed_VkOffset3D;

typedef struct packed_VkExtent3D {
    uint32_t width;
    uint32_t height;
    uint32_t depth;
} packed_VkExtent3D;

typedef struct packed_VkBufferImageCopy {
    VkDeviceSize bufferOffset;
    uint32_t bufferRowLength;
    uint32_t bufferImageHeight;
    packed_VkImageSubresourceLayers imageSubresource;
    packed_VkOffset3D imageOffset;
    packed_VkExtent3D imageExtent;
} packed_VkBufferImageCopy;

typedef struct packed_VkBufferMemoryBarrier {
    VkStructureType sType;
    uint64_t pNext;
    VkAccessFlags srcAccessMask;
    VkAccessFlags dstAccessMask;
    uint32_t srcQueueFamilyIndex;
    uint32_t dstQueueFamilyIndex;
    yagl_object_name buffer;
    VkDeviceSize offset;
    VkDeviceSize size;
} packed_VkBufferMemoryBarrier;

typedef struct packed_VkBufferViewCreateInfo {
    VkStructureType sType;
    uint64_t pNext;
    VkBufferViewCreateFlags flags;
    yagl_object_name buffer;
    VkFormat format;
    VkDeviceSize offset;
    VkDeviceSize range;
} packed_VkBufferViewCreateInfo;

typedef union packed_VkClearColorValue {
    float float32[4];
    int32_t int32[4];
    uint32_t uint32[4];
} packed_VkClearColorValue;

typedef struct packed_VkClearDepthStencilValue {
    float depth;
    uint32_t stencil;
} packed_VkClearDepthStencilValue;

typedef union packed_VkClearValue {
    packed_VkClearColorValue color;
    packed_VkClearDepthStencilValue depthStencil;
} packed_VkClearValue;

typedef struct packed_VkClearAttachment {
    VkImageAspectFlags aspectMask;
    uint32_t colorAttachment;
    packed_VkClearValue clearValue;
} packed_VkClearAttachment;

typedef struct packed_VkOffset2D {
    int32_t x;
    int32_t y;
} packed_VkOffset2D;

typedef struct packed_VkExtent2D {
    uint32_t width;
    uint32_t height;
} packed_VkExtent2D;

typedef struct packed_VkRect2D {
    packed_VkOffset2D offset;
    packed_VkExtent2D extent;
} packed_VkRect2D;

typedef struct packed_VkClearRect {
    packed_VkRect2D rect;
    uint32_t baseArrayLayer;
    uint32_t layerCount;
} packed_VkClearRect;

typedef struct packed_VkCommandBufferAllocateInfo {
    VkStructureType sType;
    uint64_t pNext;
    yagl_object_name commandPool;
    VkCommandBufferLevel level;
    uint32_t commandBufferCount;
} packed_VkCommandBufferAllocateInfo;

typedef struct packed_VkCommandBufferInheritanceInfo {
    VkStructureType sType;
    uint64_t pNext;
    yagl_object_name renderPass;
    uint32_t subpass;
    yagl_object_name framebuffer;
    VkBool32 occlusionQueryEnable;
    VkQueryControlFlags queryFlags;
    VkQueryPipelineStatisticFlags pipelineStatistics;
} packed_VkCommandBufferInheritanceInfo;

typedef struct packed_VkCommandPoolCreateInfo {
    VkStructureType sType;
    uint64_t pNext;
    VkCommandPoolCreateFlags flags;
    uint32_t queueFamilyIndex;
} packed_VkCommandPoolCreateInfo;

typedef struct packed_VkComponentMapping {
    VkComponentSwizzle r;
    VkComponentSwizzle g;
    VkComponentSwizzle b;
    VkComponentSwizzle a;
} packed_VkComponentMapping;

typedef struct packed_VkCopyDescriptorSet {
    VkStructureType sType;
    uint64_t pNext;
    yagl_object_name srcSet;
    uint32_t srcBinding;
    uint32_t srcArrayElement;
    yagl_object_name dstSet;
    uint32_t dstBinding;
    uint32_t dstArrayElement;
    uint32_t descriptorCount;
} packed_VkCopyDescriptorSet;

typedef struct packed_VkDebugReportCallbackCreateInfoEXT {
    VkStructureType sType;
    uint64_t pNext;
    VkDebugReportFlagsEXT flags;
    uint64_t pfnCallback;
    uint64_t pUserData;
} packed_VkDebugReportCallbackCreateInfoEXT;

typedef struct packed_VkDedicatedAllocationBufferCreateInfoNV {
    VkStructureType sType;
    uint64_t pNext;
    VkBool32 dedicatedAllocation;
} packed_VkDedicatedAllocationBufferCreateInfoNV;

typedef struct packed_VkDedicatedAllocationImageCreateInfoNV {
    VkStructureType sType;
    uint64_t pNext;
    VkBool32 dedicatedAllocation;
} packed_VkDedicatedAllocationImageCreateInfoNV;

typedef struct packed_VkDedicatedAllocationMemoryAllocateInfoNV {
    VkStructureType sType;
    uint64_t pNext;
    yagl_object_name image;
    yagl_object_name buffer;
} packed_VkDedicatedAllocationMemoryAllocateInfoNV;

typedef struct packed_VkDescriptorBufferInfo {
    yagl_object_name buffer;
    VkDeviceSize offset;
    VkDeviceSize range;
} packed_VkDescriptorBufferInfo;

typedef struct packed_VkDescriptorImageInfo {
    yagl_object_name sampler;
    yagl_object_name imageView;
    VkImageLayout imageLayout;
} packed_VkDescriptorImageInfo;

typedef struct packed_VkDescriptorPoolSize {
    VkDescriptorType type;
    uint32_t descriptorCount;
} packed_VkDescriptorPoolSize;

typedef struct packed_VkDispatchIndirectCommand {
    uint32_t x;
    uint32_t y;
    uint32_t z;
} packed_VkDispatchIndirectCommand;

typedef struct packed_VkDisplayModeParametersKHR {
    packed_VkExtent2D visibleRegion;
    uint32_t refreshRate;
} packed_VkDisplayModeParametersKHR;

typedef struct packed_VkDisplayModeCreateInfoKHR {
    VkStructureType sType;
    uint64_t pNext;
    VkDisplayModeCreateFlagsKHR flags;
    packed_VkDisplayModeParametersKHR parameters;
} packed_VkDisplayModeCreateInfoKHR;

typedef struct packed_VkDisplayPlaneCapabilitiesKHR {
    VkDisplayPlaneAlphaFlagsKHR supportedAlpha;
    packed_VkOffset2D minSrcPosition;
    packed_VkOffset2D maxSrcPosition;
    packed_VkExtent2D minSrcExtent;
    packed_VkExtent2D maxSrcExtent;
    packed_VkOffset2D minDstPosition;
    packed_VkOffset2D maxDstPosition;
    packed_VkExtent2D minDstExtent;
    packed_VkExtent2D maxDstExtent;
} packed_VkDisplayPlaneCapabilitiesKHR;

typedef struct packed_VkDisplayPresentInfoKHR {
    VkStructureType sType;
    uint64_t pNext;
    packed_VkRect2D srcRect;
    packed_VkRect2D dstRect;
    VkBool32 persistent;
} packed_VkDisplayPresentInfoKHR;

typedef struct packed_VkDrawIndexedIndirectCommand {
    uint32_t indexCount;
    uint32_t instanceCount;
    uint32_t firstIndex;
    int32_t vertexOffset;
    uint32_t firstInstance;
} packed_VkDrawIndexedIndirectCommand;

typedef struct packed_VkDrawIndirectCommand {
    uint32_t vertexCount;
    uint32_t instanceCount;
    uint32_t firstVertex;
    uint32_t firstInstance;
} packed_VkDrawIndirectCommand;

typedef struct packed_VkEventCreateInfo {
    VkStructureType sType;
    uint64_t pNext;
    VkEventCreateFlags flags;
} packed_VkEventCreateInfo;

typedef struct packed_VkExportMemoryAllocateInfoNV {
    VkStructureType sType;
    uint64_t pNext;
    VkExternalMemoryHandleTypeFlagsNV handleTypes;
} packed_VkExportMemoryAllocateInfoNV;

typedef struct packed_VkExtensionProperties {
    char extensionName[VK_MAX_EXTENSION_NAME_SIZE];
    uint32_t specVersion;
} packed_VkExtensionProperties;

typedef struct packed_VkImageFormatProperties {
    packed_VkExtent3D maxExtent;
    uint32_t maxMipLevels;
    uint32_t maxArrayLayers;
    VkSampleCountFlags sampleCounts;
    VkDeviceSize maxResourceSize;
} packed_VkImageFormatProperties;

typedef struct packed_VkExternalImageFormatPropertiesNV {
    packed_VkImageFormatProperties imageFormatProperties;
    VkExternalMemoryFeatureFlagsNV externalMemoryFeatures;
    VkExternalMemoryHandleTypeFlagsNV exportFromImportedHandleTypes;
    VkExternalMemoryHandleTypeFlagsNV compatibleHandleTypes;
} packed_VkExternalImageFormatPropertiesNV;

typedef struct packed_VkExternalMemoryImageCreateInfoNV {
    VkStructureType sType;
    uint64_t pNext;
    VkExternalMemoryHandleTypeFlagsNV handleTypes;
} packed_VkExternalMemoryImageCreateInfoNV;

typedef struct packed_VkFenceCreateInfo {
    VkStructureType sType;
    uint64_t pNext;
    VkFenceCreateFlags flags;
} packed_VkFenceCreateInfo;

typedef struct packed_VkFormatProperties {
    VkFormatFeatureFlags linearTilingFeatures;
    VkFormatFeatureFlags optimalTilingFeatures;
    VkFormatFeatureFlags bufferFeatures;
} packed_VkFormatProperties;

typedef struct packed_VkImageBlit {
    packed_VkImageSubresourceLayers srcSubresource;
    packed_VkOffset3D srcOffsets[2];
    packed_VkImageSubresourceLayers dstSubresource;
    packed_VkOffset3D dstOffsets[2];
} packed_VkImageBlit;

typedef struct packed_VkImageCopy {
    packed_VkImageSubresourceLayers srcSubresource;
    packed_VkOffset3D srcOffset;
    packed_VkImageSubresourceLayers dstSubresource;
    packed_VkOffset3D dstOffset;
    packed_VkExtent3D extent;
} packed_VkImageCopy;

typedef struct packed_VkImageSubresourceRange {
    VkImageAspectFlags aspectMask;
    uint32_t baseMipLevel;
    uint32_t levelCount;
    uint32_t baseArrayLayer;
    uint32_t layerCount;
} packed_VkImageSubresourceRange;

typedef struct packed_VkImageMemoryBarrier {
    VkStructureType sType;
    uint64_t pNext;
    VkAccessFlags srcAccessMask;
    VkAccessFlags dstAccessMask;
    VkImageLayout oldLayout;
    VkImageLayout newLayout;
    uint32_t srcQueueFamilyIndex;
    uint32_t dstQueueFamilyIndex;
    yagl_object_name image;
    packed_VkImageSubresourceRange subresourceRange;
} packed_VkImageMemoryBarrier;

typedef struct packed_VkImageResolve {
    packed_VkImageSubresourceLayers srcSubresource;
    packed_VkOffset3D srcOffset;
    packed_VkImageSubresourceLayers dstSubresource;
    packed_VkOffset3D dstOffset;
    packed_VkExtent3D extent;
} packed_VkImageResolve;

typedef struct packed_VkImageSubresource {
    VkImageAspectFlags aspectMask;
    uint32_t mipLevel;
    uint32_t arrayLayer;
} packed_VkImageSubresource;

typedef struct packed_VkImageViewCreateInfo {
    VkStructureType sType;
    uint64_t pNext;
    VkImageViewCreateFlags flags;
    yagl_object_name image;
    VkImageViewType viewType;
    VkFormat format;
    packed_VkComponentMapping components;
    packed_VkImageSubresourceRange subresourceRange;
} packed_VkImageViewCreateInfo;

typedef struct packed_VkLayerProperties {
    char layerName[VK_MAX_EXTENSION_NAME_SIZE];
    uint32_t specVersion;
    uint32_t implementationVersion;
    char description[VK_MAX_DESCRIPTION_SIZE];
} packed_VkLayerProperties;

typedef struct packed_VkMappedMemoryRange {
    VkStructureType sType;
    uint64_t pNext;
    yagl_object_name memory;
    VkDeviceSize offset;
    VkDeviceSize size;
} packed_VkMappedMemoryRange;

typedef struct packed_VkMemoryAllocateInfo {
    VkStructureType sType;
    uint64_t pNext;
    VkDeviceSize allocationSize;
    uint32_t memoryTypeIndex;
} packed_VkMemoryAllocateInfo;

typedef struct packed_VkMemoryBarrier {
    VkStructureType sType;
    uint64_t pNext;
    VkAccessFlags srcAccessMask;
    VkAccessFlags dstAccessMask;
} packed_VkMemoryBarrier;

typedef struct packed_VkMemoryHeap {
    VkDeviceSize size;
    VkMemoryHeapFlags flags;
} packed_VkMemoryHeap;

typedef struct packed_VkMemoryRequirements {
    VkDeviceSize size;
    VkDeviceSize alignment;
    uint32_t memoryTypeBits;
} packed_VkMemoryRequirements;

typedef struct packed_VkMemoryType {
    VkMemoryPropertyFlags propertyFlags;
    uint32_t heapIndex;
} packed_VkMemoryType;

typedef struct packed_VkPhysicalDeviceFeatures {
    VkBool32 robustBufferAccess;
    VkBool32 fullDrawIndexUint32;
    VkBool32 imageCubeArray;
    VkBool32 independentBlend;
    VkBool32 geometryShader;
    VkBool32 tessellationShader;
    VkBool32 sampleRateShading;
    VkBool32 dualSrcBlend;
    VkBool32 logicOp;
    VkBool32 multiDrawIndirect;
    VkBool32 drawIndirectFirstInstance;
    VkBool32 depthClamp;
    VkBool32 depthBiasClamp;
    VkBool32 fillModeNonSolid;
    VkBool32 depthBounds;
    VkBool32 wideLines;
    VkBool32 largePoints;
    VkBool32 alphaToOne;
    VkBool32 multiViewport;
    VkBool32 samplerAnisotropy;
    VkBool32 textureCompressionETC2;
    VkBool32 textureCompressionASTC_LDR;
    VkBool32 textureCompressionBC;
    VkBool32 occlusionQueryPrecise;
    VkBool32 pipelineStatisticsQuery;
    VkBool32 vertexPipelineStoresAndAtomics;
    VkBool32 fragmentStoresAndAtomics;
    VkBool32 shaderTessellationAndGeometryPointSize;
    VkBool32 shaderImageGatherExtended;
    VkBool32 shaderStorageImageExtendedFormats;
    VkBool32 shaderStorageImageMultisample;
    VkBool32 shaderStorageImageReadWithoutFormat;
    VkBool32 shaderStorageImageWriteWithoutFormat;
    VkBool32 shaderUniformBufferArrayDynamicIndexing;
    VkBool32 shaderSampledImageArrayDynamicIndexing;
    VkBool32 shaderStorageBufferArrayDynamicIndexing;
    VkBool32 shaderStorageImageArrayDynamicIndexing;
    VkBool32 shaderClipDistance;
    VkBool32 shaderCullDistance;
    VkBool32 shaderFloat64;
    VkBool32 shaderInt64;
    VkBool32 shaderInt16;
    VkBool32 shaderResourceResidency;
    VkBool32 shaderResourceMinLod;
    VkBool32 sparseBinding;
    VkBool32 sparseResidencyBuffer;
    VkBool32 sparseResidencyImage2D;
    VkBool32 sparseResidencyImage3D;
    VkBool32 sparseResidency2Samples;
    VkBool32 sparseResidency4Samples;
    VkBool32 sparseResidency8Samples;
    VkBool32 sparseResidency16Samples;
    VkBool32 sparseResidencyAliased;
    VkBool32 variableMultisampleRate;
    VkBool32 inheritedQueries;
} packed_VkPhysicalDeviceFeatures;

typedef struct packed_VkPhysicalDeviceLimits {
    uint32_t maxImageDimension1D;
    uint32_t maxImageDimension2D;
    uint32_t maxImageDimension3D;
    uint32_t maxImageDimensionCube;
    uint32_t maxImageArrayLayers;
    uint32_t maxTexelBufferElements;
    uint32_t maxUniformBufferRange;
    uint32_t maxStorageBufferRange;
    uint32_t maxPushConstantsSize;
    uint32_t maxMemoryAllocationCount;
    uint32_t maxSamplerAllocationCount;
    VkDeviceSize bufferImageGranularity;
    VkDeviceSize sparseAddressSpaceSize;
    uint32_t maxBoundDescriptorSets;
    uint32_t maxPerStageDescriptorSamplers;
    uint32_t maxPerStageDescriptorUniformBuffers;
    uint32_t maxPerStageDescriptorStorageBuffers;
    uint32_t maxPerStageDescriptorSampledImages;
    uint32_t maxPerStageDescriptorStorageImages;
    uint32_t maxPerStageDescriptorInputAttachments;
    uint32_t maxPerStageResources;
    uint32_t maxDescriptorSetSamplers;
    uint32_t maxDescriptorSetUniformBuffers;
    uint32_t maxDescriptorSetUniformBuffersDynamic;
    uint32_t maxDescriptorSetStorageBuffers;
    uint32_t maxDescriptorSetStorageBuffersDynamic;
    uint32_t maxDescriptorSetSampledImages;
    uint32_t maxDescriptorSetStorageImages;
    uint32_t maxDescriptorSetInputAttachments;
    uint32_t maxVertexInputAttributes;
    uint32_t maxVertexInputBindings;
    uint32_t maxVertexInputAttributeOffset;
    uint32_t maxVertexInputBindingStride;
    uint32_t maxVertexOutputComponents;
    uint32_t maxTessellationGenerationLevel;
    uint32_t maxTessellationPatchSize;
    uint32_t maxTessellationControlPerVertexInputComponents;
    uint32_t maxTessellationControlPerVertexOutputComponents;
    uint32_t maxTessellationControlPerPatchOutputComponents;
    uint32_t maxTessellationControlTotalOutputComponents;
    uint32_t maxTessellationEvaluationInputComponents;
    uint32_t maxTessellationEvaluationOutputComponents;
    uint32_t maxGeometryShaderInvocations;
    uint32_t maxGeometryInputComponents;
    uint32_t maxGeometryOutputComponents;
    uint32_t maxGeometryOutputVertices;
    uint32_t maxGeometryTotalOutputComponents;
    uint32_t maxFragmentInputComponents;
    uint32_t maxFragmentOutputAttachments;
    uint32_t maxFragmentDualSrcAttachments;
    uint32_t maxFragmentCombinedOutputResources;
    uint32_t maxComputeSharedMemorySize;
    uint32_t maxComputeWorkGroupCount[3];
    uint32_t maxComputeWorkGroupInvocations;
    uint32_t maxComputeWorkGroupSize[3];
    uint32_t subPixelPrecisionBits;
    uint32_t subTexelPrecisionBits;
    uint32_t mipmapPrecisionBits;
    uint32_t maxDrawIndexedIndexValue;
    uint32_t maxDrawIndirectCount;
    float maxSamplerLodBias;
    float maxSamplerAnisotropy;
    uint32_t maxViewports;
    uint32_t maxViewportDimensions[2];
    float viewportBoundsRange[2];
    uint32_t viewportSubPixelBits;
    uint64_t minMemoryMapAlignment;
    VkDeviceSize minTexelBufferOffsetAlignment;
    VkDeviceSize minUniformBufferOffsetAlignment;
    VkDeviceSize minStorageBufferOffsetAlignment;
    int32_t minTexelOffset;
    uint32_t maxTexelOffset;
    int32_t minTexelGatherOffset;
    uint32_t maxTexelGatherOffset;
    float minInterpolationOffset;
    float maxInterpolationOffset;
    uint32_t subPixelInterpolationOffsetBits;
    uint32_t maxFramebufferWidth;
    uint32_t maxFramebufferHeight;
    uint32_t maxFramebufferLayers;
    VkSampleCountFlags framebufferColorSampleCounts;
    VkSampleCountFlags framebufferDepthSampleCounts;
    VkSampleCountFlags framebufferStencilSampleCounts;
    VkSampleCountFlags framebufferNoAttachmentsSampleCounts;
    uint32_t maxColorAttachments;
    VkSampleCountFlags sampledImageColorSampleCounts;
    VkSampleCountFlags sampledImageIntegerSampleCounts;
    VkSampleCountFlags sampledImageDepthSampleCounts;
    VkSampleCountFlags sampledImageStencilSampleCounts;
    VkSampleCountFlags storageImageSampleCounts;
    uint32_t maxSampleMaskWords;
    VkBool32 timestampComputeAndGraphics;
    float timestampPeriod;
    uint32_t maxClipDistances;
    uint32_t maxCullDistances;
    uint32_t maxCombinedClipAndCullDistances;
    uint32_t discreteQueuePriorities;
    float pointSizeRange[2];
    float lineWidthRange[2];
    float pointSizeGranularity;
    float lineWidthGranularity;
    VkBool32 strictLines;
    VkBool32 standardSampleLocations;
    VkDeviceSize optimalBufferCopyOffsetAlignment;
    VkDeviceSize optimalBufferCopyRowPitchAlignment;
    VkDeviceSize nonCoherentAtomSize;
} packed_VkPhysicalDeviceLimits;

typedef struct packed_VkPhysicalDeviceMemoryProperties {
    uint32_t memoryTypeCount;
    packed_VkMemoryType memoryTypes[VK_MAX_MEMORY_TYPES];
    uint32_t memoryHeapCount;
    packed_VkMemoryHeap memoryHeaps[VK_MAX_MEMORY_HEAPS];
} packed_VkPhysicalDeviceMemoryProperties;

typedef struct packed_VkPhysicalDeviceSparseProperties {
    VkBool32 residencyStandard2DBlockShape;
    VkBool32 residencyStandard2DMultisampleBlockShape;
    VkBool32 residencyStandard3DBlockShape;
    VkBool32 residencyAlignedMipSize;
    VkBool32 residencyNonResidentStrict;
} packed_VkPhysicalDeviceSparseProperties;

typedef struct packed_VkPhysicalDeviceProperties {
    uint32_t apiVersion;
    uint32_t driverVersion;
    uint32_t vendorID;
    uint32_t deviceID;
    VkPhysicalDeviceType deviceType;
    char deviceName[VK_MAX_PHYSICAL_DEVICE_NAME_SIZE];
    uint8_t pipelineCacheUUID[VK_UUID_SIZE];
    packed_VkPhysicalDeviceLimits limits;
    packed_VkPhysicalDeviceSparseProperties sparseProperties;
} packed_VkPhysicalDeviceProperties;

typedef struct packed_VkPipelineColorBlendAttachmentState {
    VkBool32 blendEnable;
    VkBlendFactor srcColorBlendFactor;
    VkBlendFactor dstColorBlendFactor;
    VkBlendOp colorBlendOp;
    VkBlendFactor srcAlphaBlendFactor;
    VkBlendFactor dstAlphaBlendFactor;
    VkBlendOp alphaBlendOp;
    VkColorComponentFlags colorWriteMask;
} packed_VkPipelineColorBlendAttachmentState;

typedef struct packed_VkStencilOpState {
    VkStencilOp failOp;
    VkStencilOp passOp;
    VkStencilOp depthFailOp;
    VkCompareOp compareOp;
    uint32_t compareMask;
    uint32_t writeMask;
    uint32_t reference;
} packed_VkStencilOpState;

typedef struct packed_VkPipelineDepthStencilStateCreateInfo {
    VkStructureType sType;
    uint64_t pNext;
    VkPipelineDepthStencilStateCreateFlags flags;
    VkBool32 depthTestEnable;
    VkBool32 depthWriteEnable;
    VkCompareOp depthCompareOp;
    VkBool32 depthBoundsTestEnable;
    VkBool32 stencilTestEnable;
    packed_VkStencilOpState front;
    packed_VkStencilOpState back;
    float minDepthBounds;
    float maxDepthBounds;
} packed_VkPipelineDepthStencilStateCreateInfo;

typedef struct packed_VkPipelineInputAssemblyStateCreateInfo {
    VkStructureType sType;
    uint64_t pNext;
    VkPipelineInputAssemblyStateCreateFlags flags;
    VkPrimitiveTopology topology;
    VkBool32 primitiveRestartEnable;
} packed_VkPipelineInputAssemblyStateCreateInfo;

typedef struct packed_VkPipelineRasterizationStateCreateInfo {
    VkStructureType sType;
    uint64_t pNext;
    VkPipelineRasterizationStateCreateFlags flags;
    VkBool32 depthClampEnable;
    VkBool32 rasterizerDiscardEnable;
    VkPolygonMode polygonMode;
    VkCullModeFlags cullMode;
    VkFrontFace frontFace;
    VkBool32 depthBiasEnable;
    float depthBiasConstantFactor;
    float depthBiasClamp;
    float depthBiasSlopeFactor;
    float lineWidth;
} packed_VkPipelineRasterizationStateCreateInfo;

typedef struct packed_VkPipelineRasterizationStateRasterizationOrderAMD {
    VkStructureType sType;
    uint64_t pNext;
    VkRasterizationOrderAMD rasterizationOrder;
} packed_VkPipelineRasterizationStateRasterizationOrderAMD;

typedef struct packed_VkPipelineTessellationStateCreateInfo {
    VkStructureType sType;
    uint64_t pNext;
    VkPipelineTessellationStateCreateFlags flags;
    uint32_t patchControlPoints;
} packed_VkPipelineTessellationStateCreateInfo;

typedef struct packed_VkPushConstantRange {
    VkShaderStageFlags stageFlags;
    uint32_t offset;
    uint32_t size;
} packed_VkPushConstantRange;

typedef struct packed_VkQueryPoolCreateInfo {
    VkStructureType sType;
    uint64_t pNext;
    VkQueryPoolCreateFlags flags;
    VkQueryType queryType;
    uint32_t queryCount;
    VkQueryPipelineStatisticFlags pipelineStatistics;
} packed_VkQueryPoolCreateInfo;

typedef struct packed_VkQueueFamilyProperties {
    VkQueueFlags queueFlags;
    uint32_t queueCount;
    uint32_t timestampValidBits;
    packed_VkExtent3D minImageTransferGranularity;
} packed_VkQueueFamilyProperties;

typedef struct packed_VkSamplerCreateInfo {
    VkStructureType sType;
    uint64_t pNext;
    VkSamplerCreateFlags flags;
    VkFilter magFilter;
    VkFilter minFilter;
    VkSamplerMipmapMode mipmapMode;
    VkSamplerAddressMode addressModeU;
    VkSamplerAddressMode addressModeV;
    VkSamplerAddressMode addressModeW;
    float mipLodBias;
    VkBool32 anisotropyEnable;
    float maxAnisotropy;
    VkBool32 compareEnable;
    VkCompareOp compareOp;
    float minLod;
    float maxLod;
    VkBorderColor borderColor;
    VkBool32 unnormalizedCoordinates;
} packed_VkSamplerCreateInfo;

typedef struct packed_VkSemaphoreCreateInfo {
    VkStructureType sType;
    uint64_t pNext;
    VkSemaphoreCreateFlags flags;
} packed_VkSemaphoreCreateInfo;

typedef struct packed_VkSparseImageFormatProperties {
    VkImageAspectFlags aspectMask;
    packed_VkExtent3D imageGranularity;
    VkSparseImageFormatFlags flags;
} packed_VkSparseImageFormatProperties;

typedef struct packed_VkSparseImageMemoryBind {
    packed_VkImageSubresource subresource;
    packed_VkOffset3D offset;
    packed_VkExtent3D extent;
    yagl_object_name memory;
    VkDeviceSize memoryOffset;
    VkSparseMemoryBindFlags flags;
} packed_VkSparseImageMemoryBind;

typedef struct packed_VkSparseImageMemoryRequirements {
    packed_VkSparseImageFormatProperties formatProperties;
    uint32_t imageMipTailFirstLod;
    VkDeviceSize imageMipTailSize;
    VkDeviceSize imageMipTailOffset;
    VkDeviceSize imageMipTailStride;
} packed_VkSparseImageMemoryRequirements;

typedef struct packed_VkSparseMemoryBind {
    VkDeviceSize resourceOffset;
    VkDeviceSize size;
    yagl_object_name memory;
    VkDeviceSize memoryOffset;
    VkSparseMemoryBindFlags flags;
} packed_VkSparseMemoryBind;

typedef struct packed_VkSpecializationMapEntry {
    uint32_t constantID;
    uint32_t offset;
    uint64_t size;
} packed_VkSpecializationMapEntry;

typedef struct packed_VkSubpassDependency {
    uint32_t srcSubpass;
    uint32_t dstSubpass;
    VkPipelineStageFlags srcStageMask;
    VkPipelineStageFlags dstStageMask;
    VkAccessFlags srcAccessMask;
    VkAccessFlags dstAccessMask;
    VkDependencyFlags dependencyFlags;
} packed_VkSubpassDependency;

typedef struct packed_VkSubresourceLayout {
    VkDeviceSize offset;
    VkDeviceSize size;
    VkDeviceSize rowPitch;
    VkDeviceSize arrayPitch;
    VkDeviceSize depthPitch;
} packed_VkSubresourceLayout;

typedef struct packed_VkSurfaceCapabilitiesKHR {
    uint32_t minImageCount;
    uint32_t maxImageCount;
    packed_VkExtent2D currentExtent;
    packed_VkExtent2D minImageExtent;
    packed_VkExtent2D maxImageExtent;
    uint32_t maxImageArrayLayers;
    VkSurfaceTransformFlagsKHR supportedTransforms;
    VkSurfaceTransformFlagBitsKHR currentTransform;
    VkCompositeAlphaFlagsKHR supportedCompositeAlpha;
    VkImageUsageFlags supportedUsageFlags;
} packed_VkSurfaceCapabilitiesKHR;

typedef struct packed_VkSurfaceFormatKHR {
    VkFormat format;
    VkColorSpaceKHR colorSpace;
} packed_VkSurfaceFormatKHR;

typedef struct packed_VkVertexInputAttributeDescription {
    uint32_t location;
    uint32_t binding;
    VkFormat format;
    uint32_t offset;
} packed_VkVertexInputAttributeDescription;

typedef struct packed_VkVertexInputBindingDescription {
    uint32_t binding;
    uint32_t stride;
    VkVertexInputRate inputRate;
} packed_VkVertexInputBindingDescription;

typedef struct packed_VkViewport {
    float x;
    float y;
    float width;
    float height;
    float minDepth;
    float maxDepth;
} packed_VkViewport;

#pragma pack(pop)

#endif
