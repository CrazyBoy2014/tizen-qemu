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


#ifndef _HDS_
#define _HDS_

#define DEFAULT_HDS_GUEST_PATH      "/mnt/host"
#define DEFAULT_HDS_TAG_ID          "fileshare"
#define LIMIT_HDS_COUNT             1000
#define MAX_HDS_ID_LEN              32
#define MAX_HDS_LIST_LEN            4096

#ifdef __cplusplus
extern "C" {
#endif

enum hds_level {
    hds_level_normal = 0,
    hds_level_hidden
};

bool add_hds_list(const char *id, const char *host, const char *guest, enum hds_level level);
char *new_hds_list(const char *host, const char *guest, enum hds_level level);
void remove_hds_list(const char *id);

char *get_host_path_by_id(const char *id);
char *get_guest_path_by_id(const char *id);
enum hds_level get_hds_level_by_id(const char *id);

bool is_hds_attached(const char *id);
void set_hds_attached(const char *id, bool attached);

bool hds_is_host_path_used(const char *path);
bool hds_is_guest_path_used(const char *path);

char *get_hds_lists(void);

int hds_get_pci_available_slot_num(void);
int hds_get_num_hidden_conn(void);
#ifdef __cplusplus
}
#endif
#endif /* _HDS_ */
