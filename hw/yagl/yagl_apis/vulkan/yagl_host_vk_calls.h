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

struct yagl_api;

struct yagl_api_ps *yagl_host_vk_process_init(struct yagl_api *api);

void yagl_host_vkGetPhysicalDeviceProperties(VkPhysicalDeviceProperties *pProperties);
void yagl_host_vkGetPhysicalDeviceFeatures(VkPhysicalDeviceFeatures *pFeatures);
void yagl_host_vkGetPhysicalDeviceFormatProperties(VkFormat format, VkFormatProperties *pFormatProperties);
VkResult yagl_host_vkGetPhysicalDeviceImageFormatProperties(VkFormat format, VkImageType type, VkImageTiling tiling, VkImageUsageFlags usage, VkImageCreateFlags flags, VkImageFormatProperties *pImageFormatProperties);

#endif
