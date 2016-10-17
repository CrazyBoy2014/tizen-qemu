/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * SungMin Ha <sungmin82.ha@samsung.com>
 * GiWoong Kim <giwoong.kim@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
 * Sangho Park <sangho.p@samsung.com>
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

#ifndef CONTEXTMENU_H
#define CONTEXTMENU_H

#include <QtWidgets>

#include "emulator_common.h"
#include "detailedinfodialog.h"
#include "aboutdialog.h"
#include "screenshotdialog.h"
#include "menu/menuitem.h"
#include "menu/sdbhelper.h"
#include "input/keyboardshortcut.h"
#include "clipboard.h"

class MainWindow;

extern "C" {
#include "emul_state.h"
}

#define CLOSE_POWER_KEY_INTERVAL 1200 /* milli-seconds */
#define HARDWARE_REBOOT_INTERVAL 1000 /* milli-seconds */

class ContextMenu : public QMenu
{
    Q_OBJECT

public:
    explicit ContextMenu(QWidget *parent = 0);
    ~ContextMenu();

    QAction *getOnTopAction();

    QSignalMapper *getSwitchMapper();
    QSignalMapper *getScaleMapper();
    QSignalMapper *getControllerMapper();

    ScreenShotDialog *screenshotDialog;

public slots:
    void slotAmbiguousShortcut();

    void slotDetailedInfo();
    void slotOnTop(bool on);
    void slotOnTopShortcut();
    void slotMove();
    void slotSwitch(int index);
    void slotSwitchShortcutPrev();
    void slotSwitchShortcutNext();

    void slotScale(int scale);
    void slotScaleShortcutPrev();
    void slotScaleShortcutNext();

    void slotClipboard(int type);
    void slotClipboardShortcutPrev();
    void slotClipboardShortcutNext();

    void slotController(int index);
    void slotCloseCon();
    void slotConShortcutPrev();
    void slotConShortcutNext();

    void slotShell();
    void slotControlPanel();
    void slotRequestScreenshot();
    void slotShowScreenshot(const QPixmap &);
    void slotHostKeyboard(bool on);
    void slotAbout();

    void slotSystemReset();
    void slotDeviceReset();

    void slotForceClose();
    void slotClose();
    void slotPwkeyRelease();

    void slotUndefinedMenu();

protected:
    void createItems(QMenu *menu, QList<MenuItem *> &list);
    void createSeparator(QMenu *menu);
    void createAdvancedItem(QMenu *menu, MenuItem *item);

    void createInfoItem(QMenu *menu, MenuItem *item);
    void createOnTopItem(QMenu *menu, MenuItem *item);
    void createMoveItem(QMenu *menu, MenuItem *item);
    void createSwitchItem(QMenu *menu, MenuItem *item);
    void createScaleItem(QMenu *menu, MenuItem *item);
    void createControllerItem(QMenu *menu, MenuItem *item);
    void createClipboardItem(QMenu *menu, MenuItem *item);
    void createHostKeyboardItem(QMenu *menu, MenuItem *item);
    void createShellItem(QMenu *menu, MenuItem *item);
    void createControlPanelItem(QMenu *menu, MenuItem *item);
    void createScreenShotItem(QMenu *menu, MenuItem *item);
    void createAboutItem(QMenu *menu, MenuItem *item);
    void createSystemResetItem(QMenu *menu, MenuItem *item);
    void createForceCloseItem(QMenu *menu, MenuItem *item);
    void createCloseItem(QMenu *menu, MenuItem *item);
    bool eventFilter(QObject *obj, QEvent *event);

private:
    void launchControlPanel(QString &, QStringList &);
    QAction *addGeneralAction(QMenu *menu, const QIcon &icon,
        const QString &text, QShortcut *shortcut, const char *slot);
    void attachShortcut(QAction *action, QShortcut *shortcut, const char *slot);

    MainWindow *parent;
    QString vmName;
    DetailedInfoDialog *infoDialog;
    AboutDialog *aboutDialog;

    QMenu *advancedMenu;
    QMenu *switchMenu;
    QMenu *scaleMenu;
    QMenu *controllerMenu;
    QMenu *clipboardMenu;

    QActionGroup *switchGroup;
    QActionGroup *scaleGroup;
    QActionGroup *keyboardGroup;
    QActionGroup *controllerGroup;
    QActionGroup *clipboardGroup;

    QAction *actionDetailedInfo;
    QAction *actionOnTop;
    QAction *actionMove;
    QAction *actionShell;
    QAction *actionControlPanel;
    QAction *actionScreenShot;
    QAction *actionAbout;
    QAction *actionSystemReset;
    QAction *actionForceClose;
    QAction *actionClose;

    QSignalMapper *switchMapper;
    QSignalMapper *scaleMapper;
    QSignalMapper *controllerMapper;
    QSignalMapper *clipboardMapper;

    SdbHelper *sdbHelper;
    QTimer *longPressTimer;
    QTimer *rebootTimer;
};
#endif // CONTEXTMENU_H
