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

#ifndef SDBHELPERTHREAD_H
#define SDBHELPERTHREAD_H

#include <QtWidgets>
#include <QProcess>
#include <QThread>
#include <QDebug>

class SdbHelper;

class SdbHelperThread : public QThread
{
    Q_OBJECT
public:
    explicit SdbHelperThread(SdbHelper *parent);
    void setArguments(int command, QString& program, QList<QStringList>& args);

private:
    void run();
    SdbHelper *parent;
    QProcess *process;
    QString program;
    QList<QStringList> arguments;
    int command;
    QString errorMsg;
    QString outMsg;
    QMessageBox *showMsgBox(QMessageBox::Icon iconType, const QString &text,
        QMessageBox::StandardButtons buttons = QMessageBox::NoButton,
        QMessageBox::StandardButton defaultButton = QMessageBox::NoButton);

signals:
    void errorOccured(QString errString, int exitCode);
    void finished(QString outMsg);

public slots:
    void handleErrorOccured(QString errString, int exitCode);

};
#endif // SDBHELPERTHREAD_H
