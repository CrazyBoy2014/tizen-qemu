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

const uint32_t yagl_vk_api_num_funcs = 4;

yagl_api_func yagl_vk_api_funcs[] = {
    &yagl_func_vkGetPhysicalDeviceProperties,
    &yagl_func_vkGetPhysicalDeviceFeatures,
    &yagl_func_vkGetPhysicalDeviceFormatProperties,
    &yagl_func_vkGetPhysicalDeviceImageFormatProperties,
};
