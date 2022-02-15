/*
 * Qt UI
 *
 * Copyright (C) 2016 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Munkyu Im <munkyu.im@samsung.com>
 * seokYeon Hwang <syeon.hwang@samsung.com>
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

#include "sdbhelperthread.h"
#include "mainwindow.h"
#include "sdbhelper.h"
#include "displaybase.h"
#include "resource/ui_strings.h"

extern "C" {
#include "emul_state.h"
}

SdbHelperThread::SdbHelperThread(SdbHelper *parent)
{
    this->parent = parent;
    connect(this, SIGNAL(errorOccured(QString, int)), this, SLOT(handleErrorOccured(QString, int)));

    process = NULL;
    command = -1;
}

void SdbHelperThread::setArguments(int command, QString &program, QList<QStringList> &args)
{
    this->command = command;
    this->program = program;
    this->arguments = args;
}

void SdbHelperThread::run()
{
    if (program.isEmpty() || arguments.isEmpty())
        return;

    for (int i = 0; i < arguments.size(); ++i) {
        qDebug() << "program: " << program << arguments.at(i);
        process = new QProcess();
        process->deleteLater();
        process->start(program, arguments.at(i));
        process->waitForFinished();
        outMsg = QString::fromLocal8Bit(process->readAllStandardOutput());
        //FIXME: (sdb) general pushing log may redirect to stderr
        errorMsg = QString::fromLocal8Bit(process->readAllStandardError());
        qDebug() << "errorMsg" << errorMsg;
        qDebug() << "outMsg" << outMsg;
        if (command == SDB_INSTALL_RPM_COMMAND && i == 0 && outMsg.startsWith("ro")) {
            qWarning() << "read only platform";
            emit error(QString(MSG_MOUNT_WARNING));
            return;
        }

        //FIXME: (sdb) general sdb installation failure message is printed with stdout */
        if (command != SDB_PUSH_COMMNAD && outMsg.contains(SDB_INSTALL_FAILURE)) {
            emit errorOccured(outMsg, process->exitCode());
            return;
        }
        if (process->exitCode() || process->exitStatus()) {
            emit errorOccured(errorMsg, process->exitCode());
            return;
        }
    }
}

void SdbHelperThread::handleErrorOccured(QString errString, int exitCode)
{
    qDebug() << "exitcode: " << exitCode;
    //FIXME: (sdb) cannot returns exit code like "no space left"
    ((MainWindow *)parent->getMainWindow())->showMsgBox(QMessageBox::Warning, MSG_SDB_FAILED_PROCESSING + errString);
}
