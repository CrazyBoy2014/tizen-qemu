/*
 * Emulator Extra Package Installation Utility
 *
 * Copyright (c) 2014 Samsung Electronics Co., Ltd All Rights Reserved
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


#ifndef _EXTRA_PKGS_INSTALL_
#define _EXTRA_PKGS_INSTALL_

#define PLATFORM_DIRECTORY  "platforms"
#define IMAGE_DIRECTORY     "emulator-images"
#define ADDON_DIRECTORY     "add-ons"

#define EXT_RPM             ".rpm"

#define CMD_PKG             "package"

#define MAX_PKG_LIST        1024
#ifndef CONFIG_WIN32
#define MAX_PATH_PKG_LIST   256
#else
#define MAX_PATH_PKG_LIST   260
#endif /* CONFIG_WIN32 */

void epi_init(void);

#endif /* _EXTRA_PKGS_INSTALL_ */
