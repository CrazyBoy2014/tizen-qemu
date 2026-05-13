/*
 * Emulator Control Server - SD Card Handler
 *
 * Copyright (C) 2015 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Chulho Song     <ch81.song@samsung.com>
 * MunKyu Im       <munkyu.im@samsung.com>
 * SeokYeon Hwang  <syeon.hwang@samsung.com>
 * Sangho Park     <sangho.p@samsung.com>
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

#ifndef __SDCARD_H__
#define __SDCARD_H__

#include "qemu/osdep.h"
// #include "qemu-common.h"
#include "monitor/qdev.h"
// #include "qmp-commands.h"
#include "sysemu/blockdev.h"

#define SDCARD_DRIVER               "virtio-blk-pci"
#define SDCARD_ID_PREFIX            "device_id_sdcard"
#define NB_SUFFIXES 4
#define GROUP_SDCARD                11

#define ACT_SDCARD_DETACH           0
#define ACT_SDCARD_ATTACH           1
#define ACT_SDCARD_DETACH_STATUS    2
#define ACT_SDCARD_ATTACH_STATUS    3
#define ACT_SDCARD_DETACH_FAIL      4       /* No sdcard attached */
#define ACT_SDCARD_ATTACH_FAIL      5       /* Already sdcard attached */
#define ACT_SDCARD_NO_ATTACH_FOUND  6       /* Other sdcard attached */
#define MAXBUFLEN 1024

void ecs_sdcard_init_with_aio(void);
void handle_sdcard(char *dataBuf, size_t dataLen);

#endif /*__SDCARD_H__ */
