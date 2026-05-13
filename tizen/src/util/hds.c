/*
 * Emulator Host Directory Sharing Utility
 *
 * Copyright (c) 2015 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  Jinhyung choi   <jinhyung2.choi@samsung.com>
 *  Sangho Park     <sangho1206.park@samsung.com>
 *  YeongKyoon Lee  <yeongkyoon.lee@samsung.com>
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

#include "hds.h"

#include "qemu/osdep.h"
// #include "qmp-commands.h"
#include "hw/pci/pci.h"
#include "qapi/qapi-types-pci.h"
#include "qapi/qapi-commands-pci.h"
#include "debug_ch.h"

MULTI_DEBUG_CHANNEL(qemu, hds);

/*
 * TODO: currently it is used as a single operation.
 * But, it is needed to add mutex for future
 */
typedef struct hds_list {
    bool attached;
    char *id;
    char *host;
    char *guest;
    enum hds_level level;

    QTAILQ_ENTRY(hds_list) next;
} hds_list;

static QTAILQ_HEAD(hds_listHead, hds_list)
lists = QTAILQ_HEAD_INITIALIZER(lists);

static hds_list *find_list(const char *id)
{
    hds_list *list, *next;

    if (id == NULL) {
        return NULL;
    }

    QTAILQ_FOREACH_SAFE(list, &lists, next, next)
    {
        if (!strcmp(list->id, id)) {
            LOG_TRACE("found id. request: %s\n", id);
            return list;
        }
    }

    return NULL;
}

static char *find_new_id(void)
{
    int i = 0;
    hds_list *list;
    char id_candidate[MAX_HDS_ID_LEN];

    for (i = 0; i < LIMIT_HDS_COUNT ; i++) {
        snprintf(id_candidate, sizeof(id_candidate), "%s%d", DEFAULT_HDS_TAG_ID, i);
        LOG_TRACE("new id. check: %s\n", id_candidate);
        list = find_list(id_candidate);
        if (list == NULL) {
            LOG_INFO("new id found: %s\n", id_candidate);
            return strdup(id_candidate);
        }
    }

    LOG_INFO("new id not found: out of resources.\n");
    return NULL;
}

bool add_hds_list(const char *id, const char *host, const char *guest, enum hds_level level)
{
    hds_list *list;

    if (id == NULL || host == NULL || guest == NULL) {
        LOG_SEVERE("wrong param id:%s, host:%s, guest:%s\n", id, host, guest);
        return false;
    }

    list = find_list(id);
    if (list != NULL) {
        LOG_SEVERE("%s cannot be added. it exists already.\n", id);
        return false;
    }

    list = g_malloc0(sizeof(hds_list));
    if (list == NULL) {
        LOG_SEVERE("out of resource to add hds list.\n");
        return false;
    }

    list->id = strdup(id);
    list->host = strdup(host);
    list->guest = strdup(guest);

    list->level = level;

    QTAILQ_INSERT_TAIL(&lists, list, next);

    return true;
}

char *new_hds_list(const char *host, const char *guest, enum hds_level level)
{
    char *id = find_new_id();
    if (id == NULL) {
        LOG_SEVERE("over the max number of hds count to add hds list.\n");
        return NULL;
    }

    if (!add_hds_list(id, host, guest, level)) {
        LOG_SEVERE("failed to add list.\n");
        free(id);
        return NULL;
    }

    return id;
}

void remove_hds_list(const char *id)
{
    LOG_INFO("remove hds list request: %s\n", id);
    hds_list *list = find_list(id);
    if (list == NULL) {
        return;
    }

    if (list->id) {
        free(list->id);
    }
    if (list->host) {
        free(list->host);
    }
    if (list->guest) {
        free(list->guest);
    }

    QTAILQ_REMOVE(&lists, list, next);

    g_free(list);
}

char *get_host_path_by_id(const char *id)
{
    LOG_TRACE("get_host_path_by_id request: %s\n", id);
    hds_list *list = find_list(id);
    if (list != NULL) {
        return list->host;
    }
    return NULL;
}

char *get_guest_path_by_id(const char *id)
{
    LOG_TRACE("get_guest_path_by_id request: %s\n", id);
    hds_list *list = find_list(id);
    if (list != NULL) {
        return list->guest;
    }
    return NULL;
}

enum hds_level get_hds_level_by_id(const char *id)
{
    LOG_TRACE("get_hds_level_by_id request: %s\n", id);
    hds_list *list = find_list(id);
    if (list != NULL) {
        return list->level;
    }
    return hds_level_normal;
}

bool is_hds_attached(const char *id)
{
    hds_list *list = find_list(id);
    if (list == NULL) {
        return false;
    }

    return list->attached;
}

void set_hds_attached(const char *id, bool attached)
{
    hds_list *list = find_list(id);
    if (list == NULL) {
        LOG_SEVERE("set hds attached failed because id does not exist: %s\n", id);
        return;
    }

    list->attached = attached;
}

bool hds_is_host_path_used(const char *path)
{
    hds_list *list, *next;

    QTAILQ_FOREACH_SAFE(list, &lists, next, next)
    {
        if (!strcmp(list->host, path)) {
            LOG_TRACE("found duplicated host path. id: %s\n", list->id);
            return true;
        }
    }

    return false;
}

bool hds_is_guest_path_used(const char *path)
{
    hds_list *list, *next;

    QTAILQ_FOREACH_SAFE(list, &lists, next, next)
    {
        if (!strcmp(list->guest, path)) {
            LOG_TRACE("found duplicated guest path. id: %s\n", list->id);
            return true;
        }
    }

    return false;
}

char *get_hds_lists(void)
{
    hds_list *list, *next;
    char hds[MAX_HDS_LIST_LEN];
    int hds_size = 0;
    int list_len = MAX_HDS_LIST_LEN;
    char *list_hds = g_malloc0(list_len);

    QTAILQ_FOREACH_SAFE(list, &lists, next, next)
    {
        LOG_INFO("list id: %s\n", list->id);
        if (list->attached) {
            hds_size = snprintf(hds, sizeof(hds), "%s,%s,%s,%d,\n", list->id, list->host, list->guest, list->level);
            if (strlen(list_hds) + hds_size > list_len) {
                list_len *= 2;
                list_hds = g_realloc(list_hds, list_len);
            }
            strncat(list_hds, hds, hds_size);
        }
    }

    LOG_INFO("get_hds_list: %s\n", list_hds);

    return list_hds;
}

int hds_get_pci_available_slot_num(void)
{
    Error *err = NULL;
    PciInfoList *info;
    PciDeviceInfoList *dev;
    int pci_num = 0;

    info = qmp_query_pci(&err);
    if (err) {
        LOG_WARNING("PCI devices not supported\n");
        error_free(err);
        return 0;
    }

    assert(info != NULL);
    assert(info->value != NULL);

    for (dev = info->value->devices; dev; dev = dev->next) {
        if (dev->value->function == 0) {
            pci_num++;
        }
    }

    error_free(err);
    qapi_free_PciInfoList(info);

    LOG_INFO("# of PCI devices: %d, available: %d\n", pci_num, PCI_SLOT_MAX - pci_num);

    return PCI_SLOT_MAX - pci_num;
}

int hds_get_num_hidden_conn(void)
{
    int count = 0;
    hds_list *list, *next;

    QTAILQ_FOREACH_SAFE(list, &lists, next, next)
    {
        if (list->level == hds_level_hidden) {
            count++;
        }
    }

    return count;
}

