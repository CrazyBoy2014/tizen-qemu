/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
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

#include "detailedinfodialog.h"
#include "mainwindow.h"

extern int _qemu_argc;
extern char **_qemu_argv;

extern char tizen_target_img_path[]; //TODO: not legacy

DetailedInfoDialog::DetailedInfoDialog(QWidget *parent) :
    QDialog(parent, Qt::WindowTitleHint | Qt::WindowCloseButtonHint)
{
    QStringList imagePathList = getImagePathList();
    MainWindow *win = ((MainWindow *)parent);

    setWindowTitle("Detailed Info");

    baseLayout = new QVBoxLayout(this);
    baseLayout->setMargin(10);
    baseLayout->setSpacing(10);

    /* upside */
    upsideLayout = new QHBoxLayout(this);
    upsideLayout->setMargin(0);
    upsideLayout->setSpacing(0);

    /* VM information table */
    infoTable = new QTableWidget(this);
    infoTable->setRowCount(11);
    infoTable->setColumnCount(2);
    infoTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    infoTable->setAlternatingRowColors(true);

    infoTable->verticalHeader()->hide();
    infoTable->resizeRowsToContents();
    infoTable->horizontalHeader()->setStretchLastSection(true);
    infoTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);

    QStringList header;
    header << "Feature" << "Value";
    infoTable->setHorizontalHeaderLabels(header);

    /* table items */
    int index = 0;
    item = new QTableWidgetItem("VM Name");
    infoTable->setItem(index, 0, item);
    item = new QTableWidgetItem(win->uiInfo->vmName);
    infoTable->setItem(index++, 1, item);

    item = new QTableWidgetItem("Skin Name");
    infoTable->setItem(index, 0, item);
    item = new QTableWidgetItem(win->uiInfo->skinName);
    infoTable->setItem(index++, 1, item);

    item = new QTableWidgetItem("CPU");
    infoTable->setItem(index, 0, item);
    item = new QTableWidgetItem("x86");
    infoTable->setItem(index++, 1, item);

    item = new QTableWidgetItem("Ram Size");
    infoTable->setItem(index, 0, item);
    item = new QTableWidgetItem(QString(get_emul_ram_size()) + " MB");
    infoTable->setItem(index++, 1, item);

    item = new QTableWidgetItem("Display Resolution");
    infoTable->setItem(index, 0, item);
    item = new QTableWidgetItem(QString::number(win->uiInfo->resolution.width())
        + "x" + QString::number(win->uiInfo->resolution.height()));
    infoTable->setItem(index++, 1, item);

#if 0
    item = new QTableWidgetItem("Display Density");
    infoTable->setItem(index, 0, item);
    item = new QTableWidgetItem("0"); // TODO:
    infoTable->setItem(index++, 1, item);
#endif

    item = new QTableWidgetItem("File Sharing Path");
    infoTable->setItem(index, 0, item);
    QString sharingPath(get_emul_file_sharing_path());
    item = new QTableWidgetItem((sharingPath.isEmpty()) ? "None" : sharingPath);
    infoTable->setItem(index++, 1, item);

    item = new QTableWidgetItem("CPU Virtualization");
    infoTable->setItem(index, 0, item);
    item = new QTableWidgetItem((get_emul_cpu_accel()) ? "Enabled" : "Disabled");
    infoTable->setItem(index++, 1, item);

    item = new QTableWidgetItem("GPU Virtualization");
    infoTable->setItem(index, 0, item);
    item = new QTableWidgetItem((get_emul_gpu_accel()) ? "Enabled" : "Disabled");
    infoTable->setItem(index++, 1, item);

    for (int i = 0; i < imagePathList.size(); i++) {
        item = new QTableWidgetItem("Image Path " + QString::number(i + 1));
        infoTable->setItem(index, 0, item);
        item = new QTableWidgetItem(imagePathList[i]);
        item->setToolTip(imagePathList[i]);
        infoTable->setItem(index++, 1, item);
    }
    item = new QTableWidgetItem("Log Path");
    infoTable->setItem(index, 0, item);
    item = new QTableWidgetItem(get_log_path());
    item->setToolTip(get_log_path());
    infoTable->setItem(index++, 1, item);

    /* temp */
    item = new QTableWidgetItem("Logging Telnet Port");
    infoTable->setItem(index, 0, item);
    item = new QTableWidgetItem(QString::number(get_emul_serial_port()));
    infoTable->setItem(index++, 1, item);

    /* add double click event listener */
    connect(infoTable, SIGNAL(cellDoubleClicked(int, int)), this, SLOT(slotDoubleClicked(int, int)));

    int tableHeight = infoTable->horizontalHeader()->height();
    for (int i = 0; i < infoTable->rowCount(); i++) {
            tableHeight += infoTable->rowHeight(i);
    }
    infoTable->setMinimumWidth(200);
    infoTable->setMinimumHeight(tableHeight + 2/*border*/);
    upsideLayout->addWidget(infoTable);

    baseLayout->addLayout(upsideLayout);

    /* downside */
    downsideLayout = new QHBoxLayout(this);
    downsideLayout->setAlignment(Qt::AlignRight);
    downsideLayout->setMargin(0);

    okBtn = new QPushButton("OK", this);
    connect(okBtn, SIGNAL(clicked()), this, SLOT(close()));
    downsideLayout->addWidget(okBtn);

    baseLayout->addLayout(downsideLayout);
}

QStringList DetailedInfoDialog::getImagePathList()
{
    QStringList imagePathList;
    for (int i = 0; i <_qemu_argc; i++) {
        if (QString(_qemu_argv[i]).compare("-drive") == 0) {
            i += 1;
            QStringList splitString = QString(_qemu_argv[i]).split(",");
            QStringList splitString2 = splitString[0].split("=");
            QString drivePath = splitString2[splitString2.length() -1];
            imagePathList << drivePath;
        }
    }
    qDebug() << imagePathList;
    return imagePathList;
}

void DetailedInfoDialog::slotDoubleClicked(int nRow, int nCol)
{
    QTableWidgetItem *item;
    QString string;

    /* Feature side double click event is occured, ignore it */
    if (nCol == 0)
        return;

    item = infoTable->item(nRow, 0);
    if (item->text().compare("File Sharing Path", Qt::CaseInsensitive) == 0 ||
            item->text().compare("Image Path", Qt::CaseInsensitive) == 0 ||
            item->text().compare("Log Path", Qt::CaseInsensitive) == 0) {
        /* get path name */
        item = infoTable->item(nRow, nCol);
        if (item->text().compare("None", Qt::CaseInsensitive) == 0 ||
                item->text().compare("", Qt::CaseInsensitive) == 0) {
            /* ignore this event */
            return;
        }
    } else {
        /* ignore this event */
        return;
    }

    if (QFileInfo(item->text()).isDir() == true) {
        /* path name is a directory name */
        QDesktopServices::openUrl(QUrl("file:///" + item->text(), QUrl::TolerantMode));
    } else if (QFileInfo(item->text()).isFile() == true) {
        /* path name is a file name */
        QDesktopServices::openUrl(QUrl("file:///" + QFileInfo(item->text()).absolutePath(), QUrl::TolerantMode));
    } else {
        qDebug("wrong path name");
    }

    return;
}

void DetailedInfoDialog::showEvent(QShowEvent *event)
{
    Q_UNUSED(event)

    QWidget *win = ((QWidget *)this->parent());
    move(win->geometry().center().x() - (geometry().size().width() / 2),
        win->geometry().center().y() - (geometry().size().height() / 2));
}

DetailedInfoDialog::~DetailedInfoDialog()
{
    QTableWidgetItem *item;

    for (int i = 0; i < infoTable->rowCount(); i++) {
        for (int j = 0; j < infoTable->columnCount(); j++) {
            item = infoTable->item(i, j);
            delete item;
        }
    }

    qDebug("destroy detailed info dialog");
}
