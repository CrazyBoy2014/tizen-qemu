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

#ifndef _QEMU_YAGL_VK_API_PS_H
#define _QEMU_YAGL_VK_API_PS_H

#include "yagl_api.h"
#include <glib.h>

struct yagl_vk_driver;
struct yagl_object_map;

struct yagl_vk_api_ps
{
    struct yagl_api_ps base;

    struct yagl_vk_driver *driver;

    struct yagl_object_map *object_map;

    /*
     * We need to keep pools in a separate map in order to ensure they
     * are deleted only after all the generated objects have gone.
     */
    struct yagl_object_map *pool_map;
};

void yagl_vk_api_ps_init(struct yagl_vk_api_ps *vk_api_ps,
                         struct yagl_vk_driver *driver);

void yagl_vk_api_ps_cleanup(struct yagl_vk_api_ps *vk_api_ps);

#endif
