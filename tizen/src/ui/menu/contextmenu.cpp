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
    this->vmName = ((MainWindow *)parent)->uiInfo->vmName + " : "
        + QString::number(get_device_serial_number());

    actionDetailedInfo = NULL;
    actionTopMost = NULL;
    actionShell = NULL;
    actionControlPanel = NULL;
    actionAbout = NULL;
    actionForceClose = NULL;
    actionClose = NULL;

    longPressTimer = new QTimer(this);

    createItems();

    installEventFilter(this);
}

void ContextMenu::createItems() {
    MainWindow *win = parent;
    QAction *action = NULL;

    /* Detailed Info menu */
    actionDetailedInfo = addAction(vmName);
    actionDetailedInfo->setIcon(QIcon(QPixmap(":/icons/detailed_info.png")));
    connect(actionDetailedInfo, SIGNAL(triggered()), this, SLOT(slotDetailedInfo()));

    addSeparator();

    /* Always On Top menu */
    actionTopMost = addAction("&Always on Top");
    actionTopMost->setCheckable(true);
    connect(actionTopMost, SIGNAL(triggered(bool)), this, SLOT(slotTopMost(bool)));

    /* = Rotate menu = */
    if (win->uiInfo->mainFormList.count() > 1) {
        QMenu *rotateMenu = addMenu(QIcon(QPixmap(":/icons/rotate.png")), "&Rotate");
        QActionGroup *rotateGroup = new QActionGroup(this);
        rotateMapper = new QSignalMapper(this);
        connect(rotateMapper, SIGNAL(mapped(int)), this, SLOT(slotRotate(int)));

        action = rotateMenu->addAction("Portrait");
        action->setActionGroup(rotateGroup);
        action->setCheckable(true);
        rotateMapper->setMapping(action, 0);
        connect(action, SIGNAL(triggered()), rotateMapper, SLOT(map()));

        action = rotateMenu->addAction("Landscape");
        action->setActionGroup(rotateGroup);
        action->setCheckable(true);
        rotateMapper->setMapping(action, 270);
        connect(action, SIGNAL(triggered()), rotateMapper, SLOT(map()));

        action = rotateMenu->addAction("Reverse Portrait");
        action->setActionGroup(rotateGroup);
        action->setCheckable(true);
        rotateMapper->setMapping(action, 180);
        connect(action, SIGNAL(triggered()), rotateMapper, SLOT(map()));

        action = rotateMenu->addAction("Reverse Landscape");
        action->setActionGroup(rotateGroup);
        action->setCheckable(true);
        rotateMapper->setMapping(action, 90);
        connect(action, SIGNAL(triggered()), rotateMapper, SLOT(map()));

        action = (QAction *)rotateMapper->mapping(win->getUIState()->mainFormAngle);
        action->setChecked(true);
    }
    /* =============== */

    /* = Scale menu = */
    QMenu *scaleMenu = addMenu(QIcon(QPixmap(":/icons/scale.png")), "&Scale");
    QActionGroup *scaleGroup = new QActionGroup(this);
    scaleMapper = new QSignalMapper(this);
    connect(scaleMapper, SIGNAL(mapped(int)), this, SLOT(slotScale(int)));

    action = scaleMenu->addAction("1x");
    action->setActionGroup(scaleGroup);
    action->setCheckable(true);
    scaleMapper->setMapping(action, 100);
    connect(action, SIGNAL(triggered()), scaleMapper, SLOT(map()));

    action = scaleMenu->addAction("3/4x");
    action->setActionGroup(scaleGroup);
    action->setCheckable(true);
    scaleMapper->setMapping(action, 75);
    connect(action, SIGNAL(triggered()), scaleMapper, SLOT(map()));

    action = scaleMenu->addAction("1/2x");
    action->setActionGroup(scaleGroup);
    action->setCheckable(true);
    scaleMapper->setMapping(action, 50);
    connect(action, SIGNAL(triggered()), scaleMapper, SLOT(map()));

    action = scaleMenu->addAction("1/4x");
    action->setActionGroup(scaleGroup);
    action->setCheckable(true);
    scaleMapper->setMapping(action, 25);
    connect(action, SIGNAL(triggered()), scaleMapper, SLOT(map()));

    // TODO: interpolation

    action = (QAction *)scaleMapper->mapping(win->getUIState()->mainFormScale);
    action->setChecked(true);
    /* ============== */

    /* = Controller menu = */
    QMenu *controllerMenu = NULL;
    if (win->uiInfo->conFormList.isEmpty() == false) {
        controllerMenu = addMenu("Controller");
        QActionGroup *controllerGroup = new QActionGroup(this);
        controllerMapper = new QSignalMapper(this);
        connect(controllerMapper, SIGNAL(mapped(int)), this, SLOT(slotController(int)));

        action = controllerMenu->addAction("None");
        action->setActionGroup(controllerGroup);
        action->setCheckable(true);
        action->setChecked(true);
        connect(action, SIGNAL(triggered()), this, SLOT(slotCloseCon()));

        for (int i = 0; i < win->uiInfo->conFormList.count(); i++) {
            action = controllerMenu->addAction(win->uiInfo->conFormList.at(i)->name);
            action->setActionGroup(controllerGroup);
            action->setCheckable(true);
            controllerMapper->setMapping(action, i);
            connect(action, SIGNAL(triggered()), controllerMapper, SLOT(map()));
        }
    }

    addSeparator();

    /* = Advanced menu = */
    QMenu *advancedMenu = addMenu(QIcon(QPixmap(":/icons/advanced.png")), "Ad&vanced");

    /* Advanced > Screen Shot menu */
    action = advancedMenu->addAction("Screen Shot");
    action->setIcon(QIcon(QPixmap(":/icons/screen_shot.png")));
    connect(action, SIGNAL(triggered()), this, SLOT(slotRequestScreenshot()));

    /* = Host Keyboard menu = */
    QMenu *keyboardMenu = advancedMenu->addMenu(
        QIcon(QPixmap(":/icons/host_keyboard.png")), "&Host Keyboard");
    QActionGroup *keyboardGroup = new QActionGroup(this);

    action = keyboardMenu->addAction("On");
    action->setActionGroup(keyboardGroup);
    action->setCheckable(true);
    connect(action, SIGNAL(toggled(bool)), this, SLOT(slotHostKeyboard(bool)));

    action = keyboardMenu->addAction("Off");
    action->setActionGroup(keyboardGroup);
    action->setCheckable(true);
    action->setChecked(true);

    advancedMenu->addSeparator();

    /* Advanced > About menu */
    actionAbout = advancedMenu->addAction("&About");
    actionAbout->setIcon(QIcon(QPixmap(":/icons/about.png")));
    connect(actionAbout, SIGNAL(triggered()), this, SLOT(slotAbout()));

    /* Advanced > Force Close menu */
    actionForceClose = advancedMenu->addAction("&Force Close");
    actionForceClose->setIcon(QIcon(QPixmap(":/icons/force_close.png")));
    connect(actionForceClose, SIGNAL(triggered()), this, SLOT(slotForceClose()));
    /* ================= */

    /* Shell menu */
    actionShell = addAction("S&hell");
    actionShell->setIcon(QIcon(QPixmap(":/icons/shell.png")));
    connect(actionShell, SIGNAL(triggered()), this, SLOT(slotShell()));

    /* Control Panel menu */
    actionControlPanel = addAction("Control &Panel");
    actionControlPanel->setIcon(QIcon(QPixmap(":/icons/control_panel.png")));
    connect(actionControlPanel, SIGNAL(triggered()), this, SLOT(slotControlPanel()));

    addSeparator();

    /* Close menu */
    actionClose = addAction("&Close");
    actionClose->setIcon(QIcon(QPixmap(":/icons/close.png")));
    connect(actionClose, SIGNAL(triggered()), this, SLOT(slotClose()));
}

bool ContextMenu::eventFilter(QObject *obj, QEvent *event)
{
    ContextMenu *menu = dynamic_cast<ContextMenu *>(obj);

    if (menu != NULL &&
        (event->type() == QEvent::MouseButtonPress ||
            event->type() == QEvent::MouseButtonRelease)) {
        QMouseEvent *mouseEvent = dynamic_cast<QMouseEvent*>(event);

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

void ContextMenu::slotRotate(int angle)
{
    qDebug("rotate : %d", angle);

    parent->rotate(angle);
}

void ContextMenu::slotScale(int scale)
{
    qDebug("scale : %d", scale);

    parent->scale(scale);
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
    QString sdbSerialName = "emulator-" + sdbPort;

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
    } catch (QString error) {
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

void ContextMenu::slotControlPanel()
{
    qDebug("Control Panel");

    MainWindow *win = (MainWindow *)parent;
    QString basePortOpt = "base.port=" + QString::number(win->uiInfo->basePort);
    QString vmNameOpt = "vmname=" + win->uiInfo->vmName;

    QString ecpPath = QCoreApplication::applicationDirPath();
#ifdef CONFIG_WIN32
    ecpPath += "\\emulator-control-panel.jar";
#else
    ecpPath += "/emulator-control-panel.jar";
#endif

    QFileInfo ecpFileInfo(ecpPath);
    if (!ecpFileInfo.exists()) {
        QString msg = "Control Panel file does not exist in the following path.\n"
            + ecpFileInfo.absoluteFilePath();
        qWarning() << msg;

        QMessageBox *msgBox = new QMessageBox(QMessageBox::Warning,
            "Emulator", msg, QMessageBox::Ok, (QWidget*)parent);
        msgBox->setAttribute(Qt::WA_DeleteOnClose);
        msgBox->setModal(false);
        msgBox->show();

        return;
    }

    QString command;
#ifdef CONFIG_WIN32
    command = "javaw.exe";
#else
    command = "java";
#endif

    QStringList arguments;
    arguments << "-jar" << ecpPath << vmNameOpt << basePortOpt;

    qDebug() << command << arguments;

    try {
        QProcess::startDetached(command, arguments);
    } catch (QString error) {
        QString msg = "Failed to open Control Panel : " + error;
        qDebug() << msg;

        QMessageBox *msgBox = new QMessageBox(QMessageBox::Warning,
            "Emulator", msg, QMessageBox::Ok, (QWidget*)parent);
        msgBox->setAttribute(Qt::WA_DeleteOnClose);
        msgBox->setModal(false);
        msgBox->show();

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

QSignalMapper *ContextMenu::getRotateMapper()
{
    return rotateMapper;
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
