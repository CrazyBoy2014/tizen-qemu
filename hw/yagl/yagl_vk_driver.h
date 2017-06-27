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

#ifndef _QEMU_YAGL_VK_DRIVER_H
#define _QEMU_YAGL_VK_DRIVER_H

#include <vulkan/vulkan.h>
#include "yagl_vk_x_calls.h"

struct yagl_dyn_lib;
struct winsys_interface;

struct yagl_vk_driver {
    struct yagl_dyn_lib *dyn_lib;

    /*
     * Core Vulkan API calls.
     * @{
     */

#define X(func) \
    PFN_vk ## func func;
    YAGL_VK_FUNCS
#undef X

    /*
     * @}
     */

    VkPhysicalDevice pdev;
    VkPhysicalDeviceProperties pdev_props;
    VkPhysicalDeviceFeatures pdev_features;
    VkPhysicalDeviceMemoryProperties pdev_mem_props;

    VkInstance instance;
    VkDevice device;
    VkQueue queue;
    VkCommandPool cmd_pool;

    struct winsys_interface *wsi;

    void (*destroy)(struct yagl_vk_driver */*driver*/);
};

struct yagl_vk_driver *yagl_vk_driver_create(const char *vk_loader,
                                             struct winsys_interface *wsi);

#endif
