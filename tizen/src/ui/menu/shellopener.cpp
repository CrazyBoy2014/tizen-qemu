/*
 * Qt UI
 *
 * Copyright (C) 2015 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
 * Sangho Park <sangho1206.park@samsung.com>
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

#include "config-host.h"
#include "shellopener.h"

extern "C" {
#include "emul_state.h"
}

ShellOpener::ShellOpener()
{
    QString tmpSdbPath = QCoreApplication::applicationDirPath();
#ifdef CONFIG_WIN32
    tmpSdbPath += "\\..\\..\\..\\..\\..\\tools\\ansicon.exe";
#else
    tmpSdbPath += "/../../../../../tools/sdb";
#endif
    sdbPath = QDir::toNativeSeparators(tmpSdbPath);
}

QString ShellOpener::getSdbPath()
{
    return sdbPath;
}

void ShellOpener::openShell(QString title)
{
    qDebug() << "open the shell";

    QString command;
    QStringList arguments;

    QString sdbPort = QString::number(get_vm_device_serial_number());
    QString sdbSerialName;
    if (is_netclient_tap_attached()) {
        sdbSerialName = QString(get_emul_guest_ip());
    } else {
        sdbSerialName = "emulator-" + sdbPort;
    }

#ifdef CONFIG_WIN32
    command = sdbPath;
    arguments << "sdb" << "-s" << sdbSerialName << "shell";
#elif defined CONFIG_DARWIN
    command = QDir::toNativeSeparators(QCoreApplication::applicationDirPath() + "/sdbscript");
    arguments << sdbPath << sdbSerialName;
#else
    command = "/usr/bin/gnome-terminal";
    const QString titleOption = "--title=" + title;
    arguments << titleOption << "-x" << sdbPath << "-s" << sdbSerialName << "shell";
#endif

    qDebug() << command << arguments;

    QProcess::startDetached(command, arguments);
}

ShellOpener::~ShellOpener()
{
    qDebug("destroy shell opener");
}
