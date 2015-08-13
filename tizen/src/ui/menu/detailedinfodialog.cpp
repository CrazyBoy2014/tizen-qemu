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
#include "resource/ui_strings.h"
#include "mainwindow.h"

extern "C" {
int get_display_pixel_density(void);
}

extern int _qemu_argc;
extern char **_qemu_argv;

#define TABLE_BORDER_SIZE 2
#define TAB_BORDER_SIZE 4
#define DIALOG_HORIZ_SPACE 20
#define DIALOG_VERTIC_SPACE 60
#define DIALOG_MIN_WIDTH 200
#define DIALOG_MIN_HEIGHT 200
#define DIALOG_DEF_WIDTH 320
#define DIALOG_DEF_HEIGHT 480

DetailedInfoDialog::DetailedInfoDialog(QWidget *parent) :
    QDialog(parent)
{
    win = ((MainWindow *)parent);
    keyboardShortcut = win->getKeyboardShortcut();

    setWindowTitle(DETAILED_INFO_TITLE);
    setMinimumWidth(DIALOG_MIN_WIDTH);
    setMinimumHeight(DIALOG_MIN_HEIGHT);

    baseLayout = new QVBoxLayout(this);
    baseLayout->setMargin(10);
    baseLayout->setSpacing(10);

    /* upside */
    upsideLayout = new QHBoxLayout();
    upsideLayout->setMargin(0);
    upsideLayout->setSpacing(0);

    /* tab */
    tabWidget = new QTabWidget(this);

    /* VM information table */
    QTableWidget *vmInfo = createVmInfoTable();
    tabWidget->addTab(vmInfo, tr(DETAILED_INFO_VMTAB_TITLE));

    /* shortcut info table */
    QTableWidget *shortcutInfo = createShortcutInfoTable();
    tabWidget->addTab(shortcutInfo, tr(DETAILED_INFO_SHORTCUTTAB_TITLE));
    upsideLayout->addWidget(tabWidget);

    baseLayout->addLayout(upsideLayout);

    /* downside */
    downsideLayout = new QHBoxLayout();
    downsideLayout->setAlignment(Qt::AlignRight);
    downsideLayout->setMargin(0);

    QPushButton *okBtn = new QPushButton("OK", this);
    connect(okBtn, SIGNAL(clicked()), this, SLOT(close()));
    downsideLayout->addWidget(okBtn);

    baseLayout->addLayout(downsideLayout);

    resize(DIALOG_DEF_WIDTH, DIALOG_DEF_HEIGHT);
}

QTableWidget *DetailedInfoDialog::createVmInfoTable()
{
    vmInfoTable = new QTableWidget();

    /* horizontal headers */
    QStringList headers;
    headers << DETAILED_INFO_VMTAB_HEADER1 << DETAILED_INFO_VMTAB_HEADER2;

    vmInfoTable->setColumnCount(headers.count());
    vmInfoTable->setHorizontalHeaderLabels(headers);
    vmInfoTable->horizontalHeader()->setStretchLastSection(true);
    vmInfoTable->verticalHeader()->hide();

    vmInfoTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    vmInfoTable->setAlternatingRowColors(true);

    /* insert table items */
    int index = 0;
    insertTableRow(vmInfoTable, DETAILED_INFO_VM_NAME,
        win->uiInfo->vmName, index++);

    insertTableRow(vmInfoTable, DETAILED_INFO_SKIN_NAME,
        win->uiInfo->skinName, index++);

    insertTableRow(vmInfoTable, DETAILED_INFO_CPU, "x86", index++);

    insertTableRow(vmInfoTable, DETAILED_INFO_RAM_SIZE,
        QString::number(get_ram_size() >> 20) + " MiB", index++);

    insertTableRow(vmInfoTable, DETAILED_INFO_DPY_RESOLUTION,
        QString::number(win->uiInfo->resolution.width()) + "x" +
        QString::number(win->uiInfo->resolution.height()), index++);

    insertTableRow(vmInfoTable, DETAILED_INFO_DPY_DENSITY,
        QString::number(get_display_pixel_density()), index++);

    QString sharingPath(get_host_directory_sharing_path());
    insertTableRow(vmInfoTable, DETAILED_INFO_HDS_PATH,
        (sharingPath.isEmpty()) ? GENERIC_TEXT_NONE : sharingPath, index++);

    insertTableRow(vmInfoTable, DETAILED_INFO_CPU_VT,
        (get_emul_cpu_accel()) ? GENERIC_TEXT_ENABLED : GENERIC_TEXT_DISABLED, index++);

    insertTableRow(vmInfoTable, DETAILED_INFO_GPU_VT,
        (is_gpu_accel_enabled()) ? GENERIC_TEXT_ENABLED : GENERIC_TEXT_DISABLED, index++);

    QStringList imagePathList = getImagePathList();
    for (int i = 0; i < imagePathList.size(); i++) {
        insertTableRow(vmInfoTable, QString(DETAILED_INFO_IMAGE_PATH) + " " +
            QString::number(i + 1), imagePathList[i], index++);

        item->setToolTip(imagePathList[i]);
    }

    insertTableRow(vmInfoTable, DETAILED_INFO_LOG_PATH, get_log_path(), index++);
    item->setToolTip(get_log_path());

#if 0
    insertTableRow(vmInfoTable, DETAILED_INFO_TELNET_PORT,
        QString::number(get_emul_serial_port()), index++);
#endif

    /* add double click event listener */
    connect(vmInfoTable, SIGNAL(cellDoubleClicked(int, int)),
        this, SLOT(slotCellOpen(int, int)));

    return vmInfoTable;
}

QTableWidget *DetailedInfoDialog::createShortcutInfoTable()
{
    shortcutInfoTable = new QTableWidget();

    /* horizontal headers */
    QStringList headers;
    headers << DETAILED_INFO_SHORTCUTTAB_HEADER1 << DETAILED_INFO_SHORTCUTTAB_HEADER2;

    shortcutInfoTable->setColumnCount(headers.count());
    shortcutInfoTable->setHorizontalHeaderLabels(headers);
    shortcutInfoTable->horizontalHeader()->setStretchLastSection(true);
    shortcutInfoTable->verticalHeader()->hide();

    shortcutInfoTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    shortcutInfoTable->setAlternatingRowColors(true);

    return shortcutInfoTable;
}

void DetailedInfoDialog::updateShortcutTableItems()
{
    qDebug() << "clear" << shortcutInfoTable->rowCount() << "shortcut items";
    removeTableRows(shortcutInfoTable, 0, shortcutInfoTable->rowCount());

    /* insert shortcut info */
    setShortcutInfoTable(keyboardShortcut->getPopupMenuShortcutMap(),
                         keyboardShortcut->getPopupMenuShortcutList());
    setShortcutInfoTable(keyboardShortcut->getHwKeyShortcutMap(),
                         keyboardShortcut->getHwKeyShortcutList());
    setShortcutInfoTable(keyboardShortcut->getControllerShortcutMap(),
                         keyboardShortcut->getControllerShortcutList());

    qDebug() << shortcutInfoTable->rowCount() << "shortcut items have been inserted";
}

void DetailedInfoDialog::setShortcutInfoTable(
    QMap<QString, QString> map, QList<QShortcut *> list)
{
    int row = shortcutInfoTable->rowCount();
    QMap<QString, QString>::const_iterator mapIter = map.constBegin();

    for (int index = 0; index < list.count(); index++) {
        while (mapIter != map.constEnd()) {
            if (mapIter.value() == list.at(index)->key().toString()) {
#ifdef CONFIG_DARWIN
                QString value = mapIter.value();
                value.replace("Ctrl", "Cmd");
                insertTableRow(shortcutInfoTable, mapIter.key(), value, row++);
#else
                insertTableRow(shortcutInfoTable, mapIter.key(), mapIter.value(), row++);
#endif
                break;
            }
            ++mapIter;
        }
        mapIter = map.constBegin();
    }
}

/* override */
void DetailedInfoDialog::showEvent(QShowEvent *event)
{
    updateShortcutTableItems();

    if ((windowState() & Qt::WindowMaximized) == 0) {
        tabWidget->setCurrentIndex(0);
        resizeTableToContents(vmInfoTable);
    }

    move(win->geometry().center().x() - (geometry().size().width() / 2),
        win->geometry().center().y() - (geometry().size().height() / 2));

    QDialog::showEvent(event);
}

/* override */
void DetailedInfoDialog::resizeEvent(QResizeEvent *event)
{
    /* do nothing */

    QDialog::resizeEvent(event);
}

void DetailedInfoDialog::resizeTableToContents(QTableWidget *table)
{
    /* width */
    int tWidth = qMin(table->columnWidth(0) + table->columnWidth(1), DIALOG_DEF_WIDTH);
    tWidth += TABLE_BORDER_SIZE + TAB_BORDER_SIZE + DIALOG_HORIZ_SPACE;

    /* height */
    int tHeight = table->horizontalHeader()->height();
    for (int tRow = 0; tRow < table->rowCount(); tRow++) {
        tHeight += table->rowHeight(tRow);
    }
    tHeight += TABLE_BORDER_SIZE +
        tabWidget->tabBar()->sizeHint().height() + DIALOG_VERTIC_SPACE;

    resize(tWidth, tHeight);

    shortcutInfoTable->resizeColumnsToContents();
    vmInfoTable->resizeColumnsToContents();
}

void DetailedInfoDialog::insertTableRow(
    QTableWidget *table, QString key, QString value, int index)
{
    table->insertRow(index);
    item = new QTableWidgetItem(key);
    table->setItem(index, 0, item);
    item = new QTableWidgetItem(value);
    table->setItem(index, 1, item);
}

void DetailedInfoDialog::removeTableRows(
    QTableWidget *table, int startIndex, int lastIndex)
{
    for (int index = startIndex; index < lastIndex; index++) {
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

void DetailedInfoDialog::slotCellOpen(int nRow, int nCol)
{
    if (nCol <= 0 || nRow >= vmInfoTable->rowCount()) {
        return;
    }

    QTableWidgetItem *item = vmInfoTable->item(nRow, 0);
    qDebug() << item->text() << "item was double clicked";

    if (item->text().compare(DETAILED_INFO_HDS_PATH, Qt::CaseInsensitive) == 0 ||
        item->text().compare(DETAILED_INFO_LOG_PATH, Qt::CaseInsensitive) == 0 ||
        item->text().startsWith(DETAILED_INFO_IMAGE_PATH) == true) {
        /* get path item */
        item = vmInfoTable->item(nRow, nCol);

        if (item->text().compare(GENERIC_TEXT_NONE, Qt::CaseInsensitive) == 0 ||
            item->text().isEmpty() == true) {
            /* ignore this event */
            return;
        }
    } else {
        /* ignore this event */
        return;
    }

    QFileInfo pathInfo(item->text());
    if (pathInfo.isDir() == true) {
        /* directory path */
        QDesktopServices::openUrl(
            QUrl("file:///" + item->text(), QUrl::TolerantMode));
    } else if (pathInfo.isFile() == true) {
        /* file path */
        QDesktopServices::openUrl(
            QUrl("file:///" + pathInfo.absolutePath(), QUrl::TolerantMode));
    } else {
        qWarning() << "invalid path info:" << item->text();
    }

    return;
}

DetailedInfoDialog::~DetailedInfoDialog()
{
    qDebug("destroy detailed info dialog");
}
