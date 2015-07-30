/*
 * The strings for the emulator ui messages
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


#ifndef UISTRINGS_H
#define UISTRINGS_H

#define SDB_NOT_READY "SDB is not ready.\nPlease wait until the emulator is completely boot up."
#define SDB_NOT_EXIST "SDB file does not exist in the following path.\n"
#define CONTROLPANEL_NOT_EXIST "Control Panel file does not exist in the following path.\n"
#define FAILED_TO_GET_JAVA_PATH "Failed to get java path."
#define FAILED_TO_OPEN_CONTROLPANEL "Failed to open Control Panel : "
#define FORCE_CLOSE_POPUP "If you force stop an emulator, it may cause some problems.\n"\
                          "Are you sure you want to continue?"

/* qFatal msgs*/
#define INTERNAL_ERROR_OCCURRED "An internal error occurred.\n: "
#define EMULATOR_WILL_EXIT "\n\nEmulator will now exit."
#define MAIN_FORM_IS_NULL "main form is null"
#define IS_NOT_FOUND "is not found"
#define COULD_NOT_OPEN_1 "Couldn't open"
#define COULD_NOT_OPEN_2 "file"
#define INVALID_XML_FORMAT "Invalid xml format"

#endif /* UISTRINGS_H */
