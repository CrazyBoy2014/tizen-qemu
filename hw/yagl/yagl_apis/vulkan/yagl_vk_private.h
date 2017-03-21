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

#ifndef _QEMU_YAGL_VK_PRIVATE_H
#define _QEMU_YAGL_VK_PRIVATE_H

#include "yagl_types.h"

/*
 * Opaque type, large enough to hold either dispatchable or non dispatchable
 * Vulkan handles.
 *
 * Vulkan non dispatchable handles are defined differently depending on arch
 * bitness:
 * - x32: typedef uint64_t object
 * - x64: typedef struct object##_T *object
 *
 * Dispatchable handles are always 'typedef struct object##_T *object'.
 */
typedef uint64_t yagl_vk_handle;

yagl_vk_handle yagl_vk_object_get_handle(yagl_vk_object_name name);

#define YAGL_VK_GET_HANDLE(__VkType, __name) \
    ((__VkType)(uintptr_t)yagl_vk_object_get_handle(__name))

#define YAGL_VK_GET_HANDLE_NODISP(__VkType, __name) \
    ((__VkType)yagl_vk_object_get_handle(__name))

/*
 * Just stub. Unused on host.
 */
#define YAGL_VK_GET_GLOBAL_NAME(__VkType, __handle) \
    ((yagl_object_name)0)

/*
 * Cast VkHandle to yagl_vk_handle
 */

#define VK_TO_YAGL_HANDLE(__vk_handle) \
    ((yagl_vk_handle)(uintptr_t)__vk_handle)

#define VK_TO_YAGL_HANDLE_NODISP(__vk_handle) \
    ((yagl_vk_handle)__vk_handle)

/*
 * Cast yagl_vk_handle to VkHandle
 */

#define YAGL_TO_VK_HANDLE(__VkType, __yagl_handle ) \
    ((__VkType)(uintptr_t)__yagl_handle)

#define YAGL_TO_VK_HANDLE_NODISP(__VkType, __yagl_handle ) \
    ((__VkType)__yagl_handle)

#endif
