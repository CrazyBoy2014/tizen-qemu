/*
 * Emulator Control Server - HDS
 *
 * Copyright (c) 2013 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  Chulho Song     <ch81.song@samsung.com>
 *  Jinhyung Choi   <jinh0.choi@samsung.com>
 *  Sangho Park     <sangho.p@samsung.com>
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

#ifndef __ECS_HDS_H__
#define __ECS_HDS_H__

#include "ecs_internal.h"

#define ECS_HDS_HIDDEN_RESERVED 4

#define ECS_HDS_MSG_GROUP       100

#define ECS_HDS_ACTION_MOUNT    1
#define ECS_HDS_ACTION_UMOUNT   2
#define ECS_HDS_ACTION_PCI      98
#define ECS_HDS_ACTION_STATE    99

enum hds_act_result {
    /* FIXME: numbering & ordering */
    ECS_HDS_ACT_GET_LIST = 0,
    ECS_HDS_ACT_MOUNT_SUCCESS = 1,
    ECS_HDS_ACT_MOUNT_FAIL = 2,
    ECS_HDS_ACT_MOUNT_NOT_PERMITTED = 11,
    ECS_HDS_ACT_MOUNT_NOT_VALID_PATH = 12,
    ECS_HDS_ACT_MOUNT_DUP_HOST_PATH = 21,
    ECS_HDS_ACT_MOUNT_DUP_GUEST_PATH = 22,
    ECS_HDS_ACT_MOUNT_NO_SPACE = 23,
    ECS_HDS_ACT_UMOUNT_SUCCESS = 3,
    ECS_HDS_ACT_UMOUNT_FAIL = 4,
    ECS_HDS_ACT_UMOUNT_DETACH_FAIL = 5,
    ECS_HDS_ACT_UMOUNT_NOT_ENOUGH_LEVEL = 31,
    ECS_HDS_ACT_ADD_LIST_FOR_DEFAULT = 99
};

void msgproc_device_req_hds(ECS_Client *ccli, ECS__DeviceReq *msg, char *cmd);
void msgproc_injector_do_hds(char *cat, type_action action, const char *data);

#endif /* __ECS_HDS_H__ */
