/*
 * Emulator Control Server Extension
 *
 * Copyright (c) 2015 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  Jinhyung choi   <jinh0.choi@samsung.com>
 *  Chulho Song     <ch81.song@samsung.com>
 *  HakHyun Kim     <haken.kim@samsung.com>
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

#include "hw/pci/maru_tuner.h"

#define CMD_TUNER "tuner"

#define TUNER_MSG_SIZE  4140
#define TUNER_DATA_SIZE 4125

#define ECS_TUNER_MSG_GROUP_ECP                     1

// Tuner message action
#define TUNER_CHANGE_INFO       1
#define TUNER_GET_INFO          2
#define TUNER_CHANGE_FILE       3
#define TUNER_SYSTEM_INFO       4
#define TUNER_STILL_INFO        5
#define TUNER_CHANGE_CONF       6
#define STATUS_TUNER            221

static bool msgproc_device_req_tuner(ECS_Client* ccli, ECS__DeviceReq* msg, char * cmd);

