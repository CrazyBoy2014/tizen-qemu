/*
 * Maru device hotplug
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * SeokYeon Hwang <syeon.hwang@samsung.com>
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
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA 02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

#include "emulator.h"
#include "emul_state.h"
#include "qemu/option.h"
#include "qemu/main-loop.h"
#include "qemu/config-file.h"
#include "hw/qdev.h"
#include "qemu/event_notifier.h"
#include "qapi/qmp/qstring.h"
#include "sysemu/block-backend.h"
#include "sysemu/sysemu.h"
#include "qapi/qmp/qerror.h"
#include "qapi/qmp/qdict.h"
#include "qapi/error.h"
#include "qapi/qapi-commands-qdev.h"

#ifdef CONFIG_VIRTFS
#include "fsdev/qemu-fsdev.h"
#endif

#include "ecs/ecs.h"
#include "device_hotplug.h"
#include "ecs/ecs_hds.h"
#include "hds.h"
#include "ecs/ecs_sdcard.h"

#define HOST_KEYBOARD_DRIVER        "virtio-maru-keyboard-pci"
#define HOST_KEYBOARD_DEFAULT_ID    "HOSTKBD0"

#define FS_MOUNT_TAG                "fileshare"

#include "debug_ch.h"
MULTI_DEBUG_CHANNEL(qemu, hotplug);

struct maru_device_hotplug {
    EventNotifier notifier;

    char *opaque;
    int command;

    /* FIXME: Should we query device every time ?? */
    bool host_keyboard_attached;
    bool sdcard_attached;
};

static struct maru_device_hotplug *state;

static bool do_host_keyboard_attach(void)
{
    LOG_INFO("%s\n", __func__);

    QDict *qdict = qdict_new();
    qdict_put(qdict, "driver", qstring_from_str(HOST_KEYBOARD_DRIVER));
    qdict_put(qdict, "id", qstring_from_str(HOST_KEYBOARD_DEFAULT_ID));

    qmp_device_add(qdict, NULL, &error_abort);

    qobject_unref(qdict);

    state->host_keyboard_attached = true;

    return true;
}

static bool do_host_keyboard_detach(void)
{
    LOG_INFO("%s\n", __func__);

    QDict *qdict = qdict_new();
    qdict_put(qdict, "id", qstring_from_str(HOST_KEYBOARD_DEFAULT_ID));

    qmp_marshal_device_del(qdict, NULL, &error_abort);

    qobject_unref(qdict);

    state->host_keyboard_attached = false;

    return true;
}

static bool do_sdcard_attach(const char * const file)
{
    BlockBackend *blk;
    QemuOpts *opts;
    QDict *qdict;
    char *cmdline;

    gchar *sdcard_img = g_path_get_basename(file);
    gchar *sdcard_device_id = g_strdup_printf("device_id_%s", sdcard_img);
    gchar *sdcard_drive_id = g_strdup_printf("drive_id_%s", sdcard_img);

    /* refer from test-replication.c */
    cmdline = g_strdup_printf("driver=qcow2,node-name=sdcard,"
#ifndef CONFIG_WIN32
    //option available for posix or linux systems
    "file.locking=off,"
#endif //CONFIG_WIN32
            "file.driver=file,file.filename=%s"
            , file);
    opts = qemu_opts_parse_noisily(&qemu_drive_opts, cmdline, false);
    g_free(cmdline);
    if (!opts) {
        goto fail_attach;
    }
    qdict = qemu_opts_to_qdict(opts, NULL);
    qemu_opts_del(opts);

    blk = blk_new_open(NULL, NULL, qdict,  BDRV_O_RDWR | BDRV_O_RESIZE | BDRV_O_NO_FLUSH, &error_abort);
    if (error_abort) {
        goto fail_attach;
    }

    monitor_add_blk(blk, sdcard_device_id, &error_abort);
    if (error_abort) {
        goto fail_attach;
    }

    qdict = qdict_new();
    qdict_put(qdict, "driver", qstring_from_str(SDCARD_DRIVER));
    qdict_put(qdict, "drive", qstring_from_str(sdcard_device_id));
    /* set sdcard id as sdcard image file name */
    qdict_put(qdict, "id", qstring_from_str(sdcard_drive_id));
    qmp_device_add(qdict, NULL, &error_abort);
    qobject_unref(qdict);
    if (error_abort) {
        goto fail_attach;
    }
    state->sdcard_attached = true;
    make_send_device_ntf((char *)MSG_TYPE_SDCARD, GROUP_SDCARD,
            ACT_SDCARD_ATTACH, sdcard_img);
    g_free(sdcard_img);
    g_free(sdcard_device_id);
    g_free(sdcard_drive_id);
    return true;

fail_attach:
    LOG_WARNING("%s\n", error_get_pretty(error_abort));
    make_send_device_ntf((char *)MSG_TYPE_SDCARD, GROUP_SDCARD,
            ACT_SDCARD_ATTACH_FAIL, sdcard_img);
    g_free(sdcard_img);
    g_free(sdcard_device_id);
    g_free(sdcard_drive_id);
    return false;
}

static bool do_sdcard_detach(const char * const file)
{
    BlockBackend *blk;
    QDict *qdict;
    gchar *sdcard_img = g_path_get_basename(file);
    gchar *sdcard_device_id = g_strdup_printf("device_id_%s", sdcard_img);
    gchar *sdcard_drive_id = g_strdup_printf("drive_id_%s", sdcard_img);

    blk = blk_by_name(sdcard_device_id);
    if (!blk) {
        LOG_WARNING("cannot find sdcard name: %s\n", sdcard_device_id);
        goto fail_detach;
    }

    monitor_remove_blk(blk);
    blk_unref(blk);

    qdict = qdict_new();
    qdict_put(qdict, "id", qstring_from_str(sdcard_drive_id));
    qmp_marshal_device_del(qdict, NULL, &error_abort);
    qobject_unref(qdict);
    if (error_abort) {
        LOG_WARNING("%s\n", error_get_pretty(error_abort));
        goto fail_detach;
    }
    state->sdcard_attached = false;
    make_send_device_ntf((char *)MSG_TYPE_SDCARD, GROUP_SDCARD,
                         ACT_SDCARD_DETACH, sdcard_img);
    g_free(sdcard_img);
    g_free(sdcard_device_id);
    g_free(sdcard_drive_id);
    return true;

fail_detach:
    make_send_device_ntf((char *)MSG_TYPE_SDCARD, GROUP_SDCARD,
            ACT_SDCARD_DETACH_FAIL, sdcard_img);
    g_free(sdcard_img);
    g_free(sdcard_device_id);
    g_free(sdcard_drive_id);
    return false;
}

#ifdef CONFIG_VIRTFS
static bool do_hds_attach(const char * const id)
{
    Error *err = NULL;
    QemuOpts *fsdev;
    QDict *qdict;
    char *host;
    int len = 0;
    char *guest = NULL;
    char emuld_data[OUT_BUF_SIZE];

    fsdev = qemu_opts_create(qemu_find_opts("fsdev"),
                             id, 0, NULL);
    if (!fsdev) {
        return false;
    }

    LOG_INFO("do_hds_attach - id: %s\n", id);

    host = get_host_path_by_id((char *)id);
    if (host == NULL) {
        LOG_SEVERE("host path is null\n");
        return false;
    }

    qemu_opt_set(fsdev, "fsdriver", "local", &error_abort);
    qemu_opt_set(fsdev, "path", host, &error_abort);
    qemu_opt_set(fsdev, "security_model", "none", &error_abort);

    qemu_fsdev_add(fsdev, &err);
    if (err) {
        error_report_err(err);
        return false;
    }

    qdict = qdict_new();
    qdict_put(qdict, "driver", qstring_from_str("virtio-9p-pci"));
    qdict_put(qdict, "fsdev", qstring_from_str(id));
    qdict_put(qdict, "mount_tag", qstring_from_str(id));
    qdict_put(qdict, "id", qstring_from_str(id));

    qmp_device_add(qdict, NULL, &error_abort);

    set_hds_attached(id, true);

    qobject_unref(qdict);

    /* send mount message to emuld */

    guest = get_guest_path_by_id((char *)id);
    if (guest == NULL) {
        LOG_SEVERE("guest path is null\n");
        return false;
    }

    len = snprintf(emuld_data, sizeof(emuld_data), "%s\n%s\n", id, guest);
    LOG_INFO("send emuld to mount: %s", emuld_data);
    send_msg_to_guest(MSG_TYPE_HDS, ECS_HDS_MSG_GROUP,
            ECS_HDS_ACTION_MOUNT, emuld_data, len + 1);

    return true;
}

static bool do_hds_detach(const char * const id)
{
    QDict *qdict = qdict_new();
    qemu_fsdev_remove(id);

    qdict_put(qdict, "id", qstring_from_str(id));

    qmp_marshal_device_del(qdict, NULL, &error_abort);

    qobject_unref(qdict);

    remove_hds_list(id);

    return true;
}
#else
static bool do_hds_attach(const char * const id)
{
    LOG_WARNING("VirtFS is not enabled.\n");
    return false;
}

static bool do_hds_detach(const char * const id)
{
    LOG_WARNING("VirtFS is not enabled.\n");
    return false;
}
#endif

void do_hotplug(int command, void *opaque, size_t size)
{
    if (opaque != NULL && size > 0) {
        state->opaque = g_malloc(size);
        memcpy(state->opaque, opaque, size);
    }
    state->command = command;

    event_notifier_set(&state->notifier);
}

static void device_hotplug_handler(EventNotifier *e)
{
    event_notifier_test_and_clear(e);

    switch (state->command) {
    case ATTACH_HOST_KEYBOARD:
        do_host_keyboard_attach();
        break;
    case DETACH_HOST_KEYBOARD:
        do_host_keyboard_detach();
        break;
    case ATTACH_SDCARD:
        do_sdcard_attach(state->opaque);
        break;
    case DETACH_SDCARD:
        do_sdcard_detach(state->opaque);
        break;
    case ATTACH_HDS:
        do_hds_attach(state->opaque);
        break;
    case DETACH_HDS:
        do_hds_detach(state->opaque);
        break;
    default:
        break;
    }

    if (state->opaque != NULL) {
        g_free(state->opaque);
        state->opaque = NULL;
    }
}

static void deinit_maru_device_hotplug(Notifier *notifier, void *data)
{
    event_notifier_cleanup(&state->notifier);

    g_free(state);
}

static Notifier maru_device_hotplug_exit = { .notify = deinit_maru_device_hotplug };

void init_device_hotplug(void)
{
    state = g_malloc0(sizeof(struct maru_device_hotplug));

    event_notifier_init(&state->notifier, 0);
    event_notifier_set_handler(&state->notifier, device_hotplug_handler);

    emulator_add_exit_notifier(&maru_device_hotplug_exit);
}

bool is_host_keyboard_attached(void)
{
    return state->host_keyboard_attached;
}

bool is_sdcard_attached(void)
{
    /* TODO: support checking multi sdcard attached */
    return state->sdcard_attached;
}
