/*
 * yagl
 *
 * Copyright (c) 2000 - 2012 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Stanislav Vorobiov <s.vorobiov@samsung.com>
 * Jinhyung Jo <jinhyung.jo@samsung.com>
 * YeongKyoon Lee <yeongkyoon.lee@samsung.com>
 * Lukasz Kostyra <l.kostyra@samsung.com>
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

#include "yagl_inc/GL/gl.h"
#include "yagl_gles_offscreen.h"
#include "yagl_gles_driver.h"
#include "yagl_log.h"
#include "yagl_process.h"
#include "yagl_thread.h"
#include "yagl_backends/egl_offscreen/yagl_egl_offscreen_ts.h"

struct yagl_gles_offscreen
{
    struct yagl_gles_driver base;

    struct yagl_gles_driver *orig_driver;
};

static void YAGL_GLES_APIENTRY yagl_gles_offscreen_BindFramebufferYAGL(struct yagl_thread_state *cur_ts,
    GLenum target,
    GLuint framebuffer)
{
    cur_ts->egl_offscreen_ts->gles_driver->BindFramebuffer(target, framebuffer);
}

static void yagl_gles_offscreen_destroy(struct yagl_gles_driver *driver)
{
    struct yagl_gles_offscreen *gles_offscreen = (struct yagl_gles_offscreen*)driver;
    YAGL_LOG_NO_TS;

    YAGL_LOG_FUNC_ENTER(yagl_gles_offscreen_destroy, NULL);

    gles_offscreen->orig_driver->destroy(gles_offscreen->orig_driver);
    gles_offscreen->orig_driver = NULL;

    yagl_gles_driver_cleanup(driver);
    g_free(gles_offscreen);

    YAGL_LOG_FUNC_EXIT(NULL);
}

struct yagl_gles_driver
    *yagl_gles_offscreen_create(struct yagl_gles_driver *orig_driver)
{
    struct yagl_gles_offscreen *driver = NULL;
    YAGL_LOG_NO_TS;

    YAGL_LOG_FUNC_ENTER(yagl_gles_offscreen_create, NULL);

    driver = g_malloc0(sizeof(*driver));

    /*
     * Just copy over everything, then init our fields.
     */
    memcpy(&driver->base, orig_driver, sizeof(*orig_driver));
    driver->orig_driver = orig_driver;

    yagl_gles_driver_init(&driver->base, orig_driver->gl_version);

    driver->base.BindFramebufferYAGL = &yagl_gles_offscreen_BindFramebufferYAGL;

    driver->base.destroy = &yagl_gles_offscreen_destroy;

    YAGL_LOG_FUNC_EXIT(NULL);

    return &driver->base;
}
