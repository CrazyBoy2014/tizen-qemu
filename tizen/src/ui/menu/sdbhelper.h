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

#ifndef SDBHELPER_H
#define SDBHELPER_H

#include <QtWidgets>

class MainWindow;
class DisplayBase;

class SdbHelper : public QObject
{
    Q_OBJECT
public:
    explicit SdbHelper(MainWindow *parent, DisplayBase *displaybase);

    QString getSdbPath();
    QString getGuestDefaultPushPath();
    QString getSerialName();
    void install(QFileInfo &fi);
    void push(QList<QString> src, const QString &dest);
    void openShell(QString title);
    bool isProgressing();
    DisplayBase *getDisplayBase();
    MainWindow *getMainWindow();
    void updateGeometry(QRect rect);
    bool isSdbReady();

signals:
    void geometryChanged(QRect rect);

private:
    QString sdbPath;
#ifdef CONFIG_WIN32
    QString ansiconPath;
#endif
    bool progressing;
    MainWindow *mainWindow;
    QProgressBar *progressBar;
    QProcess *process;
    DisplayBase *displaybase;
    void setProgressing(bool isProgressing);
    void installRpm(QFileInfo &fi);

public slots:
    void handleThreadStarted();
    void handleThreadFinished();
    void handleGeometryChanged(QRect rect);
    void handleError(QString message);
};

#endif // SDBHELPER_H
