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

#include "yagl_vk_api.h"
#include "yagl_host_vk_calls.h"
#include "yagl_vk_driver.h"

static void yagl_vk_api_destroy(struct yagl_api *api)
{
    struct yagl_vk_api *vk_api = (struct yagl_vk_api *)api;

    if (vk_api->driver) {
        vk_api->driver->destroy(vk_api->driver);
        vk_api->driver = NULL;
    }

    yagl_api_cleanup(&vk_api->base);

    g_free(vk_api);
}

struct yagl_api *yagl_vk_api_create(struct yagl_vk_driver *driver)
{
    struct yagl_vk_api *vk_api = g_malloc0(sizeof(*vk_api));

    yagl_api_init(&vk_api->base);

    vk_api->base.process_init = &yagl_host_vk_process_init;
    vk_api->base.destroy = &yagl_vk_api_destroy;

    vk_api->driver = driver;

    return &vk_api->base;
}
