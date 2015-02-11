/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * SungMin Ha <sungmin82.ha@samsung.com>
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

#include <QtWidgets>

#include "contextmenu.h"
#include "mainwindow.h"
#include "menu/advancedmenuitem.h"
#include "menu/scalemenuitem.h"

#ifdef CONFIG_WIN32
#include <windows.h>
#elif defined (CONFIG_LINUX)
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#endif

ContextMenu::ContextMenu(QWidget *parent) : QMenu(parent)
{
    this->parent = (MainWindow *)parent;
    this->infoDialog = NULL;
    this->aboutDialog = NULL;
    this->screenshotDialog = NULL;
    this->vmName = this->parent->uiInfo->vmName + " : "
        + QString::number(get_device_serial_number());

    advancedMenu = NULL;
    switchMenu = NULL;
    scaleMenu = NULL;
    controllerMenu = NULL;

    actionDetailedInfo = NULL;
    actionTopMost = NULL;
    actionShell = NULL;
    actionControlPanel = NULL;
    actionScreenShot = NULL;
    actionAbout = NULL;
    actionForceClose = NULL;
    actionClose = NULL;

    longPressTimer = new QTimer(this);

    createItems(this, this->parent->uiInfo->menuList);

    installEventFilter(this);
}

void ContextMenu::createItems(QMenu *menu, QList<MenuItem *> &list)
{
    MenuItem *item = NULL;

    for (int i = 0; i < list.count(); i++) {
        item = list.at(i);

        switch (item->getType()) {
        case MenuItemType::separator:
            createSeparator(menu);
            break;
        case MenuItemType::advancedItem:
            /* Advanced menu */
            createAdvancedItem(menu, item);
            break;
        case MenuItemType::infoItem:
            /* Detailed Info menu */
            createInfoItem(menu, item);
            break;
        case MenuItemType::onTopItem:
            /* Always On Top menu */
            createOnTopItem(menu, item);
            break;
        case MenuItemType::switchItem:
            /* Rotate menu */
            createSwitchItem(menu, item);
            break;
        case MenuItemType::scaleItem:
            /* Scale menu */
            createScaleItem(menu, item);
            break;
        case MenuItemType::controllerItem:
            /* Controller menu */
            createControllerItem(menu, item);
            break;
        case MenuItemType::hostKeyboardItem:
            /* Host Keyboard menu */
            createHostKeyboardItem(menu, item);
            break;
        case MenuItemType::shellItem:
            /* Shell menu */
            createShellItem(menu, item);
            break;
        case MenuItemType::controlPanelItem:
            /* Control Panel menu */
            createControlPanelItem(menu, item);
            break;
        case MenuItemType::screenShotItem:
            /* Screen Shot menu */
            createScreenShotItem(menu, item);
            break;
        case MenuItemType::aboutItem:
            /* About menu */
            createAboutItem(menu, item);
            break;
        case MenuItemType::forceCloseItem:
            /* Force Close menu */
            createForceCloseItem(menu, item);
            break;
        case MenuItemType::closeItem:
            /* Close menu */
            createCloseItem(menu, item);
            break;
        default:
            qWarning("unknown menu item type : %d", item->getType());
        }
    }
}

void ContextMenu::createSeparator(QMenu *menu)
{
    if (menu == NULL) {
        return;
    }

    menu->addSeparator();
}

void ContextMenu::createAdvancedItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    advancedMenu = menu->addMenu(QIcon(QPixmap(":/icons/advanced.png")),
        menuName.isEmpty() ? "Advanced" : menuName);

    createItems(advancedMenu, ((AdvancedMenuItem *)item)->getMenuList());
}

void ContextMenu::createInfoItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    actionDetailedInfo = addGeneralAction(menu, QIcon(QPixmap(":/icons/detailed_info.png")),
        menuName.isEmpty() ? vmName : menuName, SLOT(slotDetailedInfo()));
}

void ContextMenu::createOnTopItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    actionTopMost = menu->addAction(menuName.isEmpty() ? "Always on Top" : menuName);
    actionTopMost->setCheckable(true);
    connect(actionTopMost, SIGNAL(triggered(bool)), this, SLOT(slotTopMost(bool)));
}

void ContextMenu::createSwitchItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QList<MainForm *> mainFormList = parent->uiInfo->mainFormList;

    if (mainFormList.isEmpty() == false) {
        QString menuName = item->getName();
        switchMenu = menu->addMenu(
            QIcon(QPixmap(":/icons/rotate.png")), menuName.isEmpty() ? "Switch" : menuName);
        QActionGroup *switchGroup = new QActionGroup(this);
        switchMapper = new QSignalMapper(this);
        connect(switchMapper, SIGNAL(mapped(int)), this, SLOT(slotSwitch(int)));

        QAction *action = NULL;
        for (int i = 0; i < mainFormList.count(); i++) {
            action = switchMenu->addAction(mainFormList.at(i)->getName());
            action->setActionGroup(switchGroup);
            action->setCheckable(true);
            switchMapper->setMapping(action, i);
            connect(action, SIGNAL(triggered()), switchMapper, SLOT(map()));
        }

        action = (QAction *) switchMapper->mapping(
            parent->getUIState()->getMainFormIndex());
        action->setChecked(true);
    } else {
        qWarning("cannot create a switchItem");
    }
}

void ContextMenu::createScaleItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QMap<int, QString> factorMap = ((ScaleMenuItem *)item)->getFactorMap();

    if (factorMap.isEmpty() == false) {
        QString menuName = item->getName();
        scaleMenu = menu->addMenu(
            QIcon(QPixmap(":/icons/scale.png")), menuName.isEmpty() ? "Scale" : menuName);
        QActionGroup *scaleGroup = new QActionGroup(this);
        scaleMapper = new QSignalMapper(this);
        connect(scaleMapper, SIGNAL(mapped(int)), this, SLOT(slotScale(int)));

        QAction *action = NULL;

        QMapIterator<int, QString> iter(factorMap);
        iter.toBack();
        while(iter.hasPrevious() == true) {
            iter.previous();

            QString factorName = iter.value();
            action = scaleMenu->addAction(
                factorName.isEmpty() ? (QString::number(iter.key()) + '%') : factorName);
            action->setActionGroup(scaleGroup);
            action->setCheckable(true);
            scaleMapper->setMapping(action, iter.key());
            connect(action, SIGNAL(triggered()), scaleMapper, SLOT(map()));
        }

        // TODO: interpolation

        action = (QAction *) scaleMapper->mapping(
            parent->getUIState()->mainFormScale);
        action->setChecked(true);
    } else {
        qWarning("cannot create a scaleItem");
    }
}

void ContextMenu::createControllerItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QList<ControllerForm *> conFormList = parent->uiInfo->conFormList;

    if (conFormList.isEmpty() == false) {
        QString menuName = item->getName();
        controllerMenu = menu->addMenu(menuName.isEmpty() ? "Controller" : menuName);
        QActionGroup *controllerGroup = new QActionGroup(this);
        controllerMapper = new QSignalMapper(this);
        connect(controllerMapper, SIGNAL(mapped(int)), this,
            SLOT(slotController(int)));

        QAction *action = NULL;
        action = controllerMenu->addAction("None");
        action->setActionGroup(controllerGroup);
        action->setCheckable(true);
        action->setChecked(true);
        connect(action, SIGNAL(triggered()), this, SLOT(slotCloseCon()));

        for (int i = 0; i < conFormList.count(); i++) {
            action = controllerMenu->addAction(conFormList.at(i)->getName());
            action->setActionGroup(controllerGroup);
            action->setCheckable(true);
            controllerMapper->setMapping(action, i);
            connect(action, SIGNAL(triggered()), controllerMapper, SLOT(map()));
        }
    } else {
        qWarning("cannot create a controllerItem");
    }
}

void ContextMenu::createHostKeyboardItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    QMenu *keyboardMenu = menu->addMenu(QIcon(QPixmap(":/icons/host_keyboard.png")),
        menuName.isEmpty() ? "Host keyboard" : menuName);
    QActionGroup *keyboardGroup = new QActionGroup(this);

    QAction *action = keyboardMenu->addAction("On");
    action->setActionGroup(keyboardGroup);
    action->setCheckable(true);
    connect(action, SIGNAL(toggled(bool)), this, SLOT(slotHostKeyboard(bool)));

    action = keyboardMenu->addAction("Off");
    action->setActionGroup(keyboardGroup);
    action->setCheckable(true);
    action->setChecked(true);
}

void ContextMenu::createShellItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    actionShell = addGeneralAction(menu, QIcon(QPixmap(":/icons/shell.png")),
        menuName.isEmpty() ? "Shell" : menuName, SLOT(slotShell()));
}

void ContextMenu::createControlPanelItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    actionControlPanel = addGeneralAction(menu, QIcon(QPixmap(":/icons/control_panel.png")),
        menuName.isEmpty() ? "Control Panel" : menuName, SLOT(slotControlPanel()));
}

void ContextMenu::createScreenShotItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    actionScreenShot = addGeneralAction(menu, QIcon(QPixmap(":/icons/screen_shot.png")),
        menuName.isEmpty() ? "Screen Shot" : menuName, SLOT(slotRequestScreenshot()));
}

void ContextMenu::createAboutItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    actionAbout = addGeneralAction(menu, QIcon(QPixmap(":/icons/about.png")),
        menuName.isEmpty() ? "About" : menuName, SLOT(slotAbout()));
}

void ContextMenu::createForceCloseItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    actionForceClose = addGeneralAction(menu, QIcon(QPixmap(":/icons/force_close.png")),
        menuName.isEmpty() ? "Force Close" : menuName, SLOT(slotForceClose()));
}

void ContextMenu::createCloseItem(QMenu *menu, MenuItem *item)
{
    if (menu == NULL || item == NULL) {
        return;
    }

    QString menuName = item->getName();
    actionClose = addGeneralAction(menu, QIcon(QPixmap(":/icons/close.png")),
        menuName.isEmpty() ? "Close" : menuName, SLOT(slotClose()));
}

QAction *ContextMenu::addGeneralAction(QMenu *menu,
    const QIcon &icon, const QString &text, const char *slot)
{
    QAction *action = menu->addAction(text);
    action->setIcon(icon);
    connect(action, SIGNAL(triggered()), this, slot);

    return action;
}

bool ContextMenu::eventFilter(QObject *obj, QEvent *event)
{
    ContextMenu *menu = dynamic_cast<ContextMenu *>(obj);

    if (menu != NULL &&
        (event->type() == QEvent::MouseButtonPress ||
            event->type() == QEvent::MouseButtonRelease)) {
        QMouseEvent *mouseEvent = dynamic_cast<QMouseEvent *>(event);

        if (mouseEvent != NULL && mouseEvent->button() == Qt::RightButton) {
            mouseEvent->ignore(); /* filtering */
            return true;
        }
    }

    return QObject::eventFilter(obj, event);
}

void ContextMenu::slotDetailedInfo()
{
    qDebug("VM info");

    if (infoDialog == NULL) {
        infoDialog = new DetailedInfoDialog((QWidget *)parent);
    }

    infoDialog->show();
}

void ContextMenu::slotTopMost(bool on)
{
    qDebug("stays on top : %s", on? "on" : "off");

#ifdef CONFIG_WIN32
    HWND hWnd = (HWND)parent->winId();
    HWND hWndInsertAfter = ((on == true) ? HWND_TOPMOST : HWND_NOTOPMOST);
    SetWindowPos(hWnd, hWndInsertAfter, parent->pos().x(), parent->pos().y(), 0, 0, SWP_NOSIZE);
#elif defined(CONFIG_LINUX)
    Display* display = XOpenDisplay(NULL);
    if (display == NULL) {
        qDebug("Error: XOpenDisplay() Failed. Always on top failed.");
        return;
    }

    XClientMessageEvent event;
    memset(&event, 0, sizeof(event));
    event.type = ClientMessage;
    event.window = parent->winId();
    event.message_type = XInternAtom(display, "_NET_WM_STATE", False);
    event.format = 32;
    event.data.l[0] = on ? 1 : 0; /* 1:_NET_WM_STATE_ADD, 0:_NET_WM_STATE_REMOVE */
    event.data.l[1] = XInternAtom(display, "_NET_WM_STATE_ABOVE", False);
    event.data.l[2] = 0; /* unused */
    event.data.l[3] = 0;
    event.data.l[4] = 0;

    XSendEvent(display, DefaultRootWindow(display), False,
        SubstructureRedirectMask | SubstructureNotifyMask, (XEvent *)&event);
    XFlush(display);

    XCloseDisplay(display);
#elif defined(CONFIG_DARWIN)
    if (on == true) {
        parent->setWindowFlags(parent->windowFlags() | Qt::WindowStaysOnTopHint);
    } else {
        parent->setWindowFlags(parent->windowFlags() & ~(Qt::WindowStaysOnTopHint));
    }

    parent->show();
#endif

    actionTopMost->setChecked(on);
    parent->getUIState()->setOnTop(on);
}

void ContextMenu::slotSwitch(int index)
{
    qDebug("switch : %d", index);

    parent->switchForm(index);
}

void ContextMenu::slotScale(int scale)
{
    qDebug("scale : %d", scale);

    parent->scaleForm(scale);
}

void ContextMenu::slotController(int index)
{
    qDebug("controller : %d", index);

    parent->openController(index,
        parent->getUIState()->conState.recentlyDockPos);
}

void ContextMenu::slotCloseCon()
{
    qDebug("controller : None");

    parent->closeController();
    parent->getUIState()->conState.conFormIndex = -1;
}

void ContextMenu::slotShell()
{
    qDebug("SDB shell");

    if (is_sdbd_initialized == 0) {
        QString msg = "SDB is not ready.\nPlease wait until the emulator is completely boot up.";
        qDebug() << msg;

        QMessageBox *msgBox = new QMessageBox(QMessageBox::Information,
            "Emulator", msg, QMessageBox::Ok, (QWidget*)parent);
        msgBox->setAttribute(Qt::WA_DeleteOnClose);
        msgBox->setModal(false);
        msgBox->show();

        return;
    }

    QString sdbPort = QString::number(get_device_serial_number());
    QString sdbSerialName;
    if (is_emul_tap_enable()) {
        sdbSerialName = QString(get_emul_guest_ip());
    } else {
        sdbSerialName = "emulator-" + sdbPort;
    }

    QString sdbPath = QCoreApplication::applicationDirPath();
#ifdef CONFIG_WIN32
    sdbPath += "\\..\\..\\ansicon.exe";
#else
    sdbPath += "/../../sdb";
#endif

    QFileInfo sdbFileInfo(sdbPath);
    if (sdbFileInfo.exists() == false) {
        QString msg = "SDB file does not exist in the following path.\n"
            + sdbFileInfo.absoluteFilePath();
        qWarning() << msg;

        QMessageBox *msgBox = new QMessageBox(QMessageBox::Warning,
            "Emulator", msg, QMessageBox::Ok, (QWidget*)parent);
        msgBox->setAttribute(Qt::WA_DeleteOnClose);
        msgBox->setModal(false);
        msgBox->show();

        return;
    }

    QString command;
    QStringList arguments;

#ifdef CONFIG_WIN32
    command = "cmd.exe";
    arguments << "/c" << "start" << sdbPath << "sdb" << "-s" << sdbSerialName << "shell";
#elif defined CONFIG_DARWIN
    command = QCoreApplication::applicationDirPath() + "/sdbscript";
    arguments << sdbSerialName;
#else
    command = "/usr/bin/gnome-terminal";
    QString title = "--title=" + vmName;
    arguments << title << "-x" << sdbPath << "-s" << sdbSerialName << "shell";
#endif

    qDebug() << command << arguments;

    try {
        QProcess::startDetached(command, arguments);
    } catch (QString &error) {
        QString msg = "Failed to open Shell : " + error;
        qDebug() << msg;

        QMessageBox *msgBox = new QMessageBox(QMessageBox::Warning,
            "Emulator", msg, QMessageBox::Ok ,(QWidget*)parent);
        msgBox->setAttribute(Qt::WA_DeleteOnClose);
        msgBox->setModal(false);
        msgBox->show();

        return;
    }
}

#ifdef CONFIG_WIN32
#define JAVA_MAX_COMMAND_LENGTH  1024
#define MY_KEY_WOW64_64KEY       0x0100

typedef BOOL (WINAPI *LPFN_ISWOW64PROCESS) (HANDLE, PBOOL);
LPFN_ISWOW64PROCESS menu_fnIsWow64Process;

static int menu_is_wow64(void)
{
    int result = 0;

    /* IsWow64Process is not available on all supported versions of Windows.
       Use GetModuleHandle to get a handle to the DLL that contains the function
       and GetProcAddress to get a pointer to the function if available. */

    menu_fnIsWow64Process = (LPFN_ISWOW64PROCESS) GetProcAddress(
        GetModuleHandle(TEXT("kernel32")),"IsWow64Process");

    if (NULL != menu_fnIsWow64Process) {
        if (!menu_fnIsWow64Process(GetCurrentProcess(),&result)) {
            // handle error
            //fprintf(stderr, "Cannot find 'IsWow64Process'\n");
        }
    }
    return result;
}

static bool menu_get_java_path(char** java_path)
{
    HKEY hKeyNew;
    HKEY hKey;
    //char strJavaRuntimePath[JAVA_MAX_COMMAND_LENGTH] = {0};
    char strChoosenName[JAVA_MAX_COMMAND_LENGTH] = {0};
    char strSubKeyName[JAVA_MAX_COMMAND_LENGTH] = {0};
    char strJavaHome[JAVA_MAX_COMMAND_LENGTH] = {0};
    int index;
    DWORD dwSubKeyNameMax = JAVA_MAX_COMMAND_LENGTH;
    DWORD dwBufLen = JAVA_MAX_COMMAND_LENGTH;

    RegOpenKeyEx(HKEY_LOCAL_MACHINE,
                "SOFTWARE\\JavaSoft\\Java Runtime Environment",
                0,
                KEY_QUERY_VALUE | KEY_ENUMERATE_SUB_KEYS | MY_KEY_WOW64_64KEY,
                &hKey);
    RegEnumKeyEx(hKey, 0, (LPSTR)strSubKeyName, &dwSubKeyNameMax,
                NULL, NULL, NULL, NULL);
    strcpy(strChoosenName, strSubKeyName);

    index = 1;
    while (ERROR_SUCCESS ==
            RegEnumKeyEx(hKey, index, (LPSTR)strSubKeyName, &dwSubKeyNameMax,
            NULL, NULL, NULL, NULL)) {
        if (strcmp(strChoosenName, strSubKeyName) < 0) {
            strcpy(strChoosenName, strSubKeyName);
        }
        index++;
    }

    RegOpenKeyEx(hKey, strChoosenName, 0,
                KEY_QUERY_VALUE | MY_KEY_WOW64_64KEY, &hKeyNew);
    RegQueryValueEx(hKeyNew, "JavaHome", NULL,
                    NULL, (LPBYTE)strJavaHome, &dwBufLen);
    RegCloseKey(hKey);

    if (strJavaHome[0] != '\0') {
        sprintf(*java_path, "%s\\bin\\javaw.exe", strJavaHome);
    } else {
        return false;
    }

    return true;
}
#endif

void ContextMenu::showPopup(QString msg)
{
    qDebug() << msg;

    QMessageBox *msgBox = new QMessageBox(QMessageBox::Warning,
        "Emulator", msg, QMessageBox::Ok, (QWidget*)parent);
    msgBox->setAttribute(Qt::WA_DeleteOnClose);
    msgBox->setModal(false);
    msgBox->show();
}

void ContextMenu::slotControlPanel()
{
    qDebug("Control Panel");

    QString basePortOpt = "base.port=" + QString::number(parent->uiInfo->basePort);
    QString vmNameOpt = "vmname=" + parent->uiInfo->vmName;

    QString ecpPath = QCoreApplication::applicationDirPath();
#ifdef CONFIG_WIN32
    ecpPath += "\\emulator-control-panel.jar";
#else
    ecpPath += "/emulator-control-panel.jar";
#endif

    QFileInfo ecpFileInfo(ecpPath);
    if (!ecpFileInfo.exists()) {
        showPopup("Control Panel file does not exist in the following path.\n"
            + ecpFileInfo.absoluteFilePath());
        return;
    }

    QString command;
    QStringList arguments;
#ifdef CONFIG_WIN32
    char* path = (char*)malloc(JAVA_MAX_COMMAND_LENGTH);
    memset(path, 0, sizeof(char) * JAVA_MAX_COMMAND_LENGTH);

    if (menu_is_wow64()) {
        arguments << "-d64";

        if (menu_get_java_path(&path)) {
            command = QString::fromLocal8Bit(path);
        } else {
            showPopup("Failed to get java path.");
            free(path);
            return;
        }
    } else {
        command = "javaw.exe";
    }
    free(path);
#else
    command = "java";
#endif

#ifdef CONFIG_DARWIN
    /* SWT Display must be created on main thread due to Cocoa restrictions */
    arguments << "-XstartOnFirstThread";
#endif
    arguments << "-jar" << ecpPath << vmNameOpt << basePortOpt;
    if (is_emul_tap_enable()) {
        arguments << "net.bridge=on";
    }
    qDebug() << command << arguments;

    try {
        QProcess::startDetached(command, arguments);
    } catch (QString &error) {
        showPopup("Failed to open Control Panel : " + error);
        return;
    }
}

void ContextMenu::slotRequestScreenshot()
{
    qDebug("request screenshot");

    parent->capture();
}

void ContextMenu::slotShowScreenshot(const QPixmap &screenshot)
{
    qDebug("show screenshot");

    if (screenshotDialog == NULL) {
        screenshotDialog = new Screenshot(this, screenshot);
    }

    screenshotDialog->refresh(screenshot);
    screenshotDialog->show();
}

void ContextMenu::slotHostKeyboard(bool on)
{
    qDebug("host keyboard : %s", on? "on" : "off");

    do_host_kbd_enable(on);
}

void ContextMenu::slotAbout()
{
    qDebug("about");

    if (aboutDialog == NULL) {
        aboutDialog = new AboutDialog((QWidget *)parent);
    }

    aboutDialog->show();
}

void ContextMenu::slotForceClose()
{
    qDebug("force close");

    QMessageBox *msg = new QMessageBox((QWidget*)parent);
    msg->setAttribute(Qt::WA_DeleteOnClose);
    msg->setWindowTitle("Emulator");
    msg->setText("If you force stop an emulator, it may cause some problems.\n"
        "Are you sure you want to continue?");
    msg->setStandardButtons(QMessageBox::Yes|QMessageBox::No);
    msg->setDefaultButton(QMessageBox::Yes);
    msg->setIcon(QMessageBox::Question);
    msg->setModal(false);
    msg->show();
    connect(msg, SIGNAL(buttonClicked(QAbstractButton *)),
                            this, SLOT(slotForceCloseSelected(QAbstractButton *)));
}

void ContextMenu::slotForceCloseSelected(QAbstractButton *btn)
{
    if (btn->text().compare("&Yes") == 0) {
        qDebug() << "exit!";
        /* force close */
        shutdown_qemu_gracefully();
    } else {
        qDebug() << "cancel";
    }
}

void ContextMenu::slotPwkeyRelease()
{
    do_hw_key_event(KEY_RELEASED, HARD_KEY_POWER);
}

void ContextMenu::slotClose()
{
    qDebug("close");
    do_hw_key_event(KEY_PRESSED, HARD_KEY_POWER);

    longPressTimer->setInterval(CLOSE_POWER_KEY_INTERVAL);
    longPressTimer->setSingleShot(true);
    connect(longPressTimer, SIGNAL(timeout()), this, SLOT(slotPwkeyRelease()));
    longPressTimer->start();
}

QSignalMapper *ContextMenu::getSwitchMapper()
{
    return switchMapper;
}

QSignalMapper *ContextMenu::getScaleMapper()
{
    return scaleMapper;
}

QSignalMapper *ContextMenu::getControllerMapper()
{
    return controllerMapper;
}

ContextMenu::~ContextMenu()
{
    qDebug("destroy menu");

    longPressTimer->stop();
}
