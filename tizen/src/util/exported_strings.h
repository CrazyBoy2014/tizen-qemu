/*
 * The strings for the emulator messages
 *
 * Copyright (C) 2015 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Sooyoung Ha <yoosah.ha@samsung.com>
 * GiWoong Kim <giwoong.kim@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
 * Sangho Park <sangho.p@samsung.com>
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


#ifndef __MARU_EXPORTED_STRINGS_H__
#define __MARU_EXPORTED_STRINGS_H__

#define FAILED_TO_ALLOCATE_MEMORY "Failed to allocate memory in qemu."
#define FAILED_TO_LOAD_KERNEL "Failed to load a kernel file the following path."
#define FAILED_TO_LOAD_BIOS "Failed to load a bios file in bios path that mentioned on document."
#define FAILED_TO_LOAD_DISK "Failed to load disk file from the following path."
#define CHECK_FILE_VALID " Check if the file is corrupted or missing.\n\n"
#define FAILED_TO_INITIALIZE_SKIN "Skin process cannot be initialized. Skin server is not ready."
#define FAILED_TO_INSTALL_EXTRAPACKAGE_1 "Extra package installation is failed.\n"
#define FAILED_TO_INSTALL_EXTRAPACKAGE_2 " must be installed MANUALLY!"
#define EMULATOR_HAS_STOPPED "Emulator has stopped working.\nA problem caused the program to stop working correctly."
#define FAILED_TO_DISPLAY_PARSING "A missing or invalid option was found during display option parsing."

/* hax error strings */
#define NO_ACCELERATOR_FOUND "No accelerator found."
#define CANNOT_INITIALIZE "Cannot initialize HAX."
#define HAX_UNKNOWN "See the emulator.log file for details."
#define HAX_OPENFAIL "Failed to open the HAX device. It might not be installed.\n"HAX_REINSTALL
#define HAX_VTXDISABLE "VT-x feature is not enabled.\n"HAX_CHECKBIOS
#define HAX_NXDISABLE "NX(Execute Disable Bit) feature is not enabled.\n"HAX_CHECKBIOS
#define HAX_CHECKBIOS "Please check your BIOS settings."
#define HAX_MEMEXCEED "The memory needed by this VM exceeds the driver limit."
#define HAX_INCOMPAT "Incompatible version of HAX is installed.\n"HAX_REINSTALL
#define HAX_CREATEFAIL "Failed to create HAX VM.\n"HAX_UNKNOWN
#define HAX_REINSTALL "Please try to install the latest Tizen HAX driver, again."

#endif /* __MARU_EXPORTED_STRINGS_H__ */
