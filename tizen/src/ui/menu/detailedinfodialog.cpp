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

DetailedInfoDialog::DetailedInfoDialog(QWidget *parent) :
    QDialog(parent, Qt::Tool | Qt::WindowTitleHint |
                    Qt::WindowCloseButtonHint | Qt::CustomizeWindowHint)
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
    tabWidget->addTab(vmInfo, tr(DETAILED_INFO_VMTAB_TITLE));
    tabWidget->addTab(shortcutInfo, tr(DETAILED_INFO_SHORTCUTTAB_TITLE));
    connect(tabWidget, SIGNAL(currentChanged(int)), this, SLOT(slotSetMaximumSize(int)));

    /* VM information table */
    vmInfoTable = new QTableWidget(vmInfo);
    vmInfoTable->setColumnCount(2);
    vmInfoTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    vmInfoTable->setAlternatingRowColors(true);
    vmInfoTable->verticalHeader()->hide();

    QStringList header;
    header << DETAILED_INFO_VMTAB_HEADER1 << DETAILED_INFO_VMTAB_HEADER2;
    vmInfoTable->setHorizontalHeaderLabels(header);

    /* shortcut info table */
    shortcutInfoTable = new QTableWidget(shortcutInfo);
    shortcutInfoTable->setColumnCount(2);
    shortcutInfoTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    shortcutInfoTable->setAlternatingRowColors(true);
    shortcutInfoTable->verticalHeader()->hide();

    header.clear();
    header << DETAILED_INFO_SHORTCUTTAB_HEADER1 << DETAILED_INFO_SHORTCUTTAB_HEADER2;
    shortcutInfoTable->setHorizontalHeaderLabels(header);

    /* table items */
    int index = 0;
    setDataTable(vmInfoTable, DETAILED_INFO_VM_NAME,
        win->uiInfo->vmName, index++);

    setDataTable(vmInfoTable, DETAILED_INFO_SKIN_NAME,
        win->uiInfo->skinName, index++);

    setDataTable(vmInfoTable, DETAILED_INFO_CPU, "x86", index++);

    setDataTable(vmInfoTable, DETAILED_INFO_RAM_SIZE,
        QString::number(get_ram_size() >> 20) + " MiB", index++);
    setDataTable(vmInfoTable, DETAILED_INFO_DPY_RESOLUTION,
        QString::number(win->uiInfo->resolution.width()) + "x" +
        QString::number(win->uiInfo->resolution.height()), index++);

    setDataTable(vmInfoTable, DETAILED_INFO_DPY_DENSITY,
        QString::number(get_display_pixel_density()), index++);

    QString sharingPath(get_emul_file_sharing_path());
    setDataTable(vmInfoTable, DETAILED_INFO_HDS_PATH,
        (sharingPath.isEmpty()) ? GENERIC_TEXT_NONE : sharingPath, index++);

    setDataTable(vmInfoTable, DETAILED_INFO_CPU_VT,
        (get_emul_cpu_accel()) ? GENERIC_TEXT_ENABLED : GENERIC_TEXT_DISABLED, index++);

    setDataTable(vmInfoTable, DETAILED_INFO_GPU_VT,
        (is_gpu_accel_enabled()) ? GENERIC_TEXT_ENABLED : GENERIC_TEXT_DISABLED, index++);

    for (int i = 0; i < imagePathList.size(); i++) {
        setDataTable(vmInfoTable, QString(DETAILED_INFO_IMAGE_PATH) + " " +
            QString::number(i + 1), imagePathList[i], index++);

        item->setToolTip(imagePathList[i]);
    }

    setDataTable(vmInfoTable, DETAILED_INFO_LOG_PATH, get_log_path(), index++);
    item->setToolTip(get_log_path());

#if 0
    setDataTable(vmInfoTable, DETAILED_INFO_TELNET_PORT,
        QString::number(get_emul_serial_port()), index++);
#endif

    /* add double click event listener */
    connect(vmInfoTable, SIGNAL(cellDoubleClicked(int, int)),
        this, SLOT(slotDoubleClicked(int, int)));

    int tableHeight = vmInfoTable->horizontalHeader()->height();
    for (int i = 0; i < vmInfoTable->rowCount(); i++) {
        tableHeight += vmInfoTable->rowHeight(i);
    }

    setMinimumWidth(DIALOG_MIN_WIDTH);
    setMinimumHeight(DIALOG_MIN_HEIGHT);
    slotSetMaximumSize(tabWidget->currentIndex());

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

    resize(DIALOG_DEF_WIDTH, DIALOG_DEF_HEIGHT);
}

void DetailedInfoDialog::slotSetMaximumSize(int tab)
{
    QTableWidget *table = NULL;
    int tRow = 0;
    int tHeight = 0;
    int tWidth = 0;

    switch (tab) {
        case 0: /* vmInfoTab */
            table = vmInfoTable;
            break;
        case 1: /* shortcutInfoTab */
            table = shortcutInfoTable;
            break;
        default:
            qWarning() << "unimplemented tab: " << tab;
            return;
    }

    table->resizeColumnsToContents();

    /* width */
    tWidth = table->columnWidth(0) + table->columnWidth(1);
    tWidth = (tWidth < DIALOG_DEF_WIDTH) ? DIALOG_DEF_WIDTH : tWidth;

    setMaximumWidth(tWidth + TABLE_BORDER_SIZE +
                             TAB_BORDER_SIZE +
                             DIALOG_HORIZ_SPACE);

    /* height */
    tHeight = table->horizontalHeader()->height();
    for (tRow = 0; tRow < table->rowCount(); tRow++) {
        tHeight += table->rowHeight(tRow);
    }

    setMaximumHeight(tHeight + TABLE_BORDER_SIZE +
                               tabWidget->tabBar()->sizeHint().height() +
                               DIALOG_VERTIC_SPACE);

    table->horizontalHeader()->setStretchLastSection(true);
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
                setDataTable(shortcutInfoTable, mapIter.key(), value, row++);
#else
                setDataTable(shortcutInfoTable, mapIter.key(), mapIter.value(), row++);
#endif
                break;
            }
            ++mapIter;
        }
        mapIter = map.constBegin();
    }
}

void DetailedInfoDialog::setDataTable(
    QTableWidget* table, QString key, QString value, int index)
{
    table->insertRow(index);
    item = new QTableWidgetItem(key);
    table->setItem(index, 0, item);
    item = new QTableWidgetItem(value);
    table->setItem(index, 1, item);
}

void DetailedInfoDialog::resizeEvent(QResizeEvent* event)
{
    int tWidth = 0, tHeight = 0;
    tWidth = event->size().width() - TAB_BORDER_SIZE - DIALOG_HORIZ_SPACE;
    tHeight = event->size().height() - tabWidget->tabBar()->sizeHint().height() -
                                       DIALOG_VERTIC_SPACE;

    vmInfoTable->resize(tWidth, tHeight);
    shortcutInfoTable->resize(tWidth, tHeight);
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
    if (item->text().compare(DETAILED_INFO_HDS_PATH, Qt::CaseInsensitive) == 0 ||
            item->text().startsWith(DETAILED_INFO_IMAGE_PATH) == true ||
            item->text().compare(DETAILED_INFO_LOG_PATH, Qt::CaseInsensitive) == 0) {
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
        QDesktopServices::openUrl(QUrl(
            "file:///" + QFileInfo(item->text()).absolutePath(), QUrl::TolerantMode));
    } else {
        qWarning("wrong path name");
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
    setShortcutInfoTable(keyboardShortcut->getPopupMenuShortcutMap(),
                         keyboardShortcut->getPopupMenuShortcutList());
    setShortcutInfoTable(keyboardShortcut->getHwKeyShortcutMap(),
                         keyboardShortcut->getHwKeyShortcutList());
    setShortcutInfoTable(keyboardShortcut->getControllerShortcutMap(),
                         keyboardShortcut->getControllerShortcutList());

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
