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
    keyboardShortcut = win->getKeyboardShortcut();

    setWindowTitle(DETAILED_INFO_TITLE);

    baseLayout = new QVBoxLayout(this);
    baseLayout->setMargin(10);
    baseLayout->setSpacing(10);

    /* upside */
    upsideLayout = new QHBoxLayout(this);
    upsideLayout->setMargin(0);
    upsideLayout->setSpacing(0);

    /* tab */
    tabWidget = new QTabWidget(this);
    QWidget *vmInfo = new QWidget;
    QWidget *shortcutInfo = new QWidget;
    tabWidget->addTab(vmInfo, tr("VM Info"));
    tabWidget->addTab(shortcutInfo, tr("Shortcut Info"));

    /* VM information table */
    vmInfoTable = new QTableWidget(vmInfo);
    vmInfoTable->setColumnCount(2);
    vmInfoTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    vmInfoTable->setAlternatingRowColors(true);
    vmInfoTable->verticalHeader()->hide();

    QStringList header;
    header << "Feature" << "Value";
    vmInfoTable->setHorizontalHeaderLabels(header);

    /* shortcut info table */
    shortcutInfoTable = new QTableWidget(shortcutInfo);
    shortcutInfoTable->setColumnCount(2);
    shortcutInfoTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    shortcutInfoTable->setAlternatingRowColors(true);
    shortcutInfoTable->verticalHeader()->hide();

    header.clear();
    header << "Function" << "Key sequence";
    shortcutInfoTable->setHorizontalHeaderLabels(header);

    /* table items */
    int index = 0;
    setDataTable(vmInfoTable, "VM Name", win->uiInfo->vmName, index++);
    setDataTable(vmInfoTable, "Skin Name", win->uiInfo->skinName, index++);
    setDataTable(vmInfoTable, "CPU", "x86", index++);
    setDataTable(vmInfoTable, "Ram Size", QString(get_emul_ram_size()) + " MB", index++);
    setDataTable(vmInfoTable, "Display Resolution",
                                        QString::number(win->uiInfo->resolution.width()) + "x" +
                                        QString::number(win->uiInfo->resolution.height()), index++);
#if 0
    setDataTable(vmInfoTable, "Display Density", "0"/* TODO: */, index++);
#endif

    QString sharingPath(get_emul_file_sharing_path());
    setDataTable(vmInfoTable, "File Sharing Path", (sharingPath.isEmpty()) ? "None" : sharingPath, index++);
    setDataTable(vmInfoTable, "CPU Virtualization", (get_emul_cpu_accel()) ? "Enabled" : "Disabled", index++);
    setDataTable(vmInfoTable, "GPU Virtualization", (get_emul_gpu_accel()) ? "Enabled" : "Disabled", index++);

    for (int i = 0; i < imagePathList.size(); i++) {
        setDataTable(vmInfoTable, "Image Path " + QString::number(i + 1),
                        imagePathList[i], index++);

        item->setToolTip(imagePathList[i]);
    }
    setDataTable(vmInfoTable, "Log Path", get_log_path(), index++);
    item->setToolTip(get_log_path());

    /* temp */
    setDataTable(vmInfoTable, "Logging Telnet Port", QString::number(get_emul_serial_port()), index++);

    /* add double click event listener */
    connect(vmInfoTable, SIGNAL(cellDoubleClicked(int, int)), this, SLOT(slotDoubleClicked(int, int)));

    int tableHeight = vmInfoTable->horizontalHeader()->height();
    for (int i = 0; i < vmInfoTable->rowCount(); i++) {
        tableHeight += vmInfoTable->rowHeight(i);
    }
    vmInfoTable->setMinimumHeight(tableHeight + TABLE_BORDER_SIZE);
    shortcutInfoTable->setMinimumHeight(tableHeight + TABLE_BORDER_SIZE);

    QSize tabSize = tabWidget->tabBar()->sizeHint();
    tabWidget->setMinimumHeight(vmInfoTable->height() + tabSize.height() + TABLE_BORDER_SIZE);

    upsideLayout->addWidget(tabWidget);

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

void DetailedInfoDialog::setShortcutInfoTable(QMap<QString, QString> map)
{
    int row = shortcutInfoTable->rowCount();
    QMap<QString, QString>::const_iterator mapIter = map.constBegin();
    while (mapIter != map.constEnd()) {
        setDataTable(shortcutInfoTable, mapIter.key(), mapIter.value(), row++);
        ++mapIter;
    }
}

void DetailedInfoDialog::setDataTable(QTableWidget* table, QString key, QString value, int index)
{
    table->insertRow(index);
    item = new QTableWidgetItem(key);
    table->setItem(index, 0, item);
    item = new QTableWidgetItem(value);
    table->setItem(index, 1, item);

    resizeTableWidth();
}

void DetailedInfoDialog::resizeTableWidth()
{
    vmInfoTable->resizeColumnsToContents();
    shortcutInfoTable->resizeColumnsToContents();

    QSize scrollBarSize = shortcutInfoTable->verticalScrollBar()->sizeHint();
    int vtWidth = vmInfoTable->columnWidth(0) + vmInfoTable->columnWidth(1) + TABLE_BORDER_SIZE;
    int stWidth = shortcutInfoTable->columnWidth(0) + shortcutInfoTable->columnWidth(1)
                                                    + scrollBarSize.width() + TABLE_BORDER_SIZE;
    int tableMinWidth = (vtWidth > stWidth) ? vtWidth : stWidth;

    vmInfoTable->setMinimumWidth(tableMinWidth);
    shortcutInfoTable->setMinimumWidth(tableMinWidth);
    tabWidget->setMinimumWidth(tableMinWidth + TAB_BORDER_SIZE);
}

void DetailedInfoDialog::removeDataTable(QTableWidget* table, int startIndex, int lastIndex)
{
    for (int cnt = startIndex; cnt < lastIndex; cnt++) {
        table->removeRow(startIndex);
    }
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

    item = vmInfoTable->item(nRow, 0);
    if (item->text().compare("File Sharing Path", Qt::CaseInsensitive) == 0 ||
            item->text().startsWith("Image Path") == true ||
            item->text().compare("Log Path", Qt::CaseInsensitive) == 0) {
        /* get path name */
        item = vmInfoTable->item(nRow, nCol);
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

    QWidget *win = parentWidget();
    move(win->geometry().center().x() - (geometry().size().width() / 2),
        win->geometry().center().y() - (geometry().size().height() / 2));

    /* insert shortcut info */
    removeDataTable(shortcutInfoTable, 0, shortcutInfoTable->rowCount());
    setShortcutInfoTable(keyboardShortcut->getPopupMenuShortcutMap());
    setShortcutInfoTable(keyboardShortcut->getHwKeyShortcutMap());
    setShortcutInfoTable(keyboardShortcut->getControllerShortcutMap());

    vmInfoTable->horizontalHeader()->setStretchLastSection(true);
    shortcutInfoTable->horizontalHeader()->setStretchLastSection(true);
}

QTableWidget *DetailedInfoDialog::getShortcutInfoTable()
{
    return shortcutInfoTable;
}

DetailedInfoDialog::~DetailedInfoDialog()
{
    qDebug("destroy detailed info dialog");

    for (int i = 0; i < vmInfoTable->rowCount(); i++) {
        for (int j = 0; j < vmInfoTable->columnCount(); j++) {
            delete vmInfoTable->item(i, j);
        }
    }

    for (int i = 0; i < shortcutInfoTable->rowCount(); i++) {
        for (int j = 0; j < shortcutInfoTable->columnCount(); j++) {
            delete shortcutInfoTable->item(i, j);
        }
    }
}
