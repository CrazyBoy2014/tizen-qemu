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

#ifndef DETAILEDINFODIALOG_H
#define DETAILEDINFODIALOG_H

#include <QtWidgets>
#include <QDialog>

#include "input/keyboardshortcut.h"

#define DETAILED_INFO_TITLE "Detailed Info"
#define TABLE_BORDER_SIZE 2
#define TAB_BORDER_SIZE 4

class DetailedInfoDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DetailedInfoDialog(QWidget *parent = 0);
    ~DetailedInfoDialog();

    QTableWidget *getShortcutInfoTable();
    void setShortcutInfoTable(QMap<QString, QString> map);
    void setDataTable(QTableWidget* table, QString key, QString value, int index);
    void removeDataTable(QTableWidget* table, int startIndex, int lastIndex);

protected:
    void showEvent(QShowEvent *event);

public slots:
    void slotDoubleClicked(int nRow, int nCol);

private:
    void resizeTableWidth();
    QStringList getImagePathList();
    QVBoxLayout *baseLayout;
    QHBoxLayout *upsideLayout;
    QTableWidget *vmInfoTable;
    QTableWidget *shortcutInfoTable;
    QTableWidgetItem *item;
    QHBoxLayout *downsideLayout;
    QPushButton *okBtn;
    KeyboardShortcut* keyboardShortcut;
    QTabWidget *tabWidget;
};

#endif // DETAILEDINFODIALOG_H
