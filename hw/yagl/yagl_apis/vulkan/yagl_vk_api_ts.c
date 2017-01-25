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

#include "yagl_vk_api_ts.h"
#include "yagl_vk_api_ps.h"
#include "yagl_vk_api.h"
#include "yagl_vk_driver.h"
#include "yagl_process.h"
#include "yagl_thread.h"
#include "yagl_log.h"

void yagl_vk_api_ts_init(struct yagl_vk_api_ts *vk_api_ts,
                         struct yagl_vk_driver *driver,
                         struct yagl_vk_api_ps *ps)
{
    vk_api_ts->driver = driver;
    vk_api_ts->ps = ps;
    vk_api_ts->api = (struct yagl_vk_api *)ps->base.api;
}

void yagl_vk_api_ts_cleanup(struct yagl_vk_api_ts *vk_api_ts)
{
}
