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

#ifndef DETAILEDINFO_DIALOG_H
#define DETAILEDINFO_DIALOG_H

#include <QtWidgets>
#include <QDialog>

#include "menu/menuitem.h"
#include "input/keyboardshortcut.h"

class DetailedInfoDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DetailedInfoDialog(QWidget *parent = 0);
    ~DetailedInfoDialog();

    void updateShortcutTableItems();
    void insertMenuShortcutInfo(QList<MenuItem *> list);

    void setShortcutInfoTable(const QMap<QString, QString>& map,
            const QList<QShortcut *>& list);
    void insertTableRow(QTableWidget *table, const QString& key,
            const QString& value, const QString& tooltip);
    void insertTableRow(QTableWidget *table, const QString& key,
            const QString& value);
    void removeTableRows(QTableWidget *table, int startIndex, int lastIndex);

public slots:
    void slotCellOpen(int nRow, int nCol);

protected:
    void showEvent(QShowEvent *event);
    void resizeEvent(QResizeEvent *event);

private:
    QTableWidget *createVmInfoTable();
    QTableWidget *createShortcutInfoTable();
    void resizeTableToContents(QTableWidget *table);

    QStringList getImagePathList(); // TODO:

    MainWindow *win;
    QVBoxLayout *baseLayout;
    QHBoxLayout *upsideLayout;
    QHBoxLayout *downsideLayout;

    QTabWidget *tabWidget;
    QTableWidget *vmInfoTable;
    QTableWidget *shortcutInfoTable;
    KeyboardShortcut* keyboardShortcut;
};

#endif // DETAILEDINFO_DIALOG_H
