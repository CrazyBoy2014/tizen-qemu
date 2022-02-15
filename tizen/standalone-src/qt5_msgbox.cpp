/*
 * Qt MessageBox
 *
 * Copyright (C) 2015 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Jihye Won <jihye.won1@samsung.com>
 * GiWoong Kim <giwoong.kim@samsung.com>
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

#include <QtWidgets>
#include <QMessageBox>
#include <QMessageBox>
#include <stdlib.h>
#include "../../config-host.h"

#define MAX_MESSAGE_LEN 2048

QMessageBox::Icon getIconType(int icon)
{
    QMessageBox::Icon ret;
    switch(icon){
    case 0:
        ret = QMessageBox::NoIcon;
        break;
    case 1:
        ret = QMessageBox::Information;
        break;
    case 2:
        ret = QMessageBox::Warning;
        break;
    case 3:
        ret = QMessageBox::Critical;
        break;
    case 4:
        ret = QMessageBox::Question;
        break;
    default:
        ret = QMessageBox::NoIcon;
        break;
    }
    return ret;
}

static void createMsgBox(int argc, char *argv[])
{
#ifdef CONFIG_WIN32
    char *tmp_msg = (char *)malloc(MAX_MESSAGE_LEN);
    int index = 3;
    strcpy(tmp_msg, argv[index]);

    while(argv[++index] != NULL) {
        strcat(tmp_msg, " ");
        strcat(tmp_msg, argv[index]);
    }
    strcpy(argv[3], tmp_msg);
    free(tmp_msg);
#endif

    QMessageBox *msgBox = new QMessageBox(
        getIconType(atoi(argv[1])), // icon
        argv[2],  // title
        argv[3],  // message
        QMessageBox::Ok);
    msgBox->setDefaultButton(QMessageBox::Ok);
    msgBox->setWindowModality(Qt::ApplicationModal);
    msgBox->setWindowFlags(Qt::WindowStaysOnTopHint);
    msgBox->show();
}

int main(int argc, char *argv[])
{
    //check arguments
    if(argc < 4)
    {
        qCritical("qt5_dialog needs correct arguments");
        return 1;
    }
    else if(argv[2] == NULL || argv[3] == NULL)
    {
        qCritical("qt5_dialog title or message is null");
        return 1;
    }
    else
    {
        QApplication msgApp(argc, argv);
        createMsgBox(argc, argv);
        return msgApp.exec();
    }
}
