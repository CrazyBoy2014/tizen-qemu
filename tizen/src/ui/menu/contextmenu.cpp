#include <QtWidgets>

#include "contextmenu.h"
#include "mainwindow.h"
#include "detailedinfodialog.h"
#include "aboutdialog.h"

ContextMenu::ContextMenu(QWidget *parent) :
    QMenu(parent)
{
    MainWindow *win = (MainWindow *)this->parent();

    /* Detailed Info menu */
    QAction *action = addAction(win->uiInfo->vmName + " : "
                                + QString::number(win->uiInfo->basePort));
    action->setIcon(QIcon(QPixmap(":/icons/detailed_info.png")));
    connect(action, SIGNAL(triggered()), this, SLOT(slotDetailedInfo()));

    addSeparator();

    /* Always On Top menu */
    action = addAction("&Always on Top");
    action->setCheckable(true);
    connect(action, SIGNAL(triggered(bool)), this, SLOT(slotTopMost(bool)));

    /* = Rotate menu = */
    QMenu *rotateMenu = addMenu(QIcon(QPixmap(":/icons/rotate.png")), "Rotate");
    QActionGroup *rotateGroup = new QActionGroup(this);
    QSignalMapper *rotateMapper = new QSignalMapper(this);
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

    action = (QAction *)rotateMapper->mapping(win->getUIState()->layoutAngle);
    action->setChecked(true);
    /* =============== */

    /* = Scale menu = */
    QMenu *scaleMenu = addMenu(QIcon(QPixmap(":/icons/scale.png")), "Scale");
    QActionGroup *scaleGroup = new QActionGroup(this);
    QSignalMapper *scaleMapper = new QSignalMapper(this);
    connect(scaleMapper, SIGNAL(mapped(int)), this, SLOT(slotScale(int)));

    action = scaleMenu->addAction("1x");
    action->setActionGroup(scaleGroup);
    action->setCheckable(true);
    //action->setChecked(true); /* default */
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

    action = (QAction *)scaleMapper->mapping(win->getUIState()->layoutScale);
    action->setChecked(true);
    /* ============== */

    addSeparator();

    /* = Controller menu = */
    QMenu *controllerMenu = NULL;
    if (win->uiInfo->controllerList.isEmpty() == false) {
        controllerMenu = addMenu("Controller");
        QActionGroup *controllerGroup = new QActionGroup(this);
        QSignalMapper *controllerMapper = new QSignalMapper(this);
        connect(controllerMapper, SIGNAL(mapped(int)), this, SLOT(slotController(int)));

        for (int i = 0; i < win->uiInfo->controllerList.count(); i++) {
            action = controllerMenu->addAction(win->uiInfo->controllerList.at(i)->name);
            action->setActionGroup(controllerGroup);
            action->setCheckable(true);
            controllerMapper->setMapping(action, i);
            connect(action, SIGNAL(triggered()), controllerMapper, SLOT(map()));
        }

        action = (QAction *)controllerMapper->mapping(0);
        action->setChecked(true);
    }

    /* = Advanced menu = */
    QMenu *advancedMenu = addMenu(QIcon(QPixmap(":/icons/advanced.png")), "Advanced");

    /* Advanced > Screen Shot menu */
    action = advancedMenu->addAction("Screen Shot");
    action->setIcon(QIcon(QPixmap(":/icons/screen_shot.png")));

    advancedMenu->addSeparator();

    /* Advanced > About menu */
    action = advancedMenu->addAction("About");
    action->setIcon(QIcon(QPixmap(":/icons/about.png")));
    connect(action, SIGNAL(triggered()), this, SLOT(slotAbout()));

    /* Advanced > Force Close menu */
    action = advancedMenu->addAction("Force Close");
    action->setIcon(QIcon(QPixmap(":/icons/force_close.png")));
    connect(action, SIGNAL(triggered()), this, SLOT(slotForceClose()));
    /* ================= */

    /* Shell menu */
    action = addAction("Shell");
    action->setIcon(QIcon(QPixmap(":/icons/shell.png")));
    connect(action, SIGNAL(triggered()), this, SLOT(slotShell()));

    /* Control Panel menu */
    action = addAction("Control Panel");
    action->setIcon(QIcon(QPixmap(":/icons/control_panel.png")));

    addSeparator();

    /* Close menu */
    longPressTimer = new QTimer(this);
    action = addAction("&Close");
    action->setIcon(QIcon(QPixmap(":/icons/close.png")));
    connect(action, SIGNAL(triggered()), this, SLOT(slotClose()));
}

void ContextMenu::slotDetailedInfo()
{
    qDebug("VM info");

    DetailedInfoDialog dialog((QWidget *)this->parent());
    dialog.exec();
}

void ContextMenu::slotTopMost(bool check)
{
    qDebug("stays on top : %s", check? "true" : "false");

    QWidget *win = ((QWidget *)this->parent());
    if (check == true) {
        win->setWindowFlags(win->windowFlags() | Qt::WindowStaysOnTopHint);
    } else {
        win->setWindowFlags(win->windowFlags() & ~(Qt::WindowStaysOnTopHint));
    }

    win->show();
}

void ContextMenu::slotRotate(int angle)
{
    qDebug("rotate : %d", angle);

    ((MainWindow *)this->parent())->rotate(angle);
}

void ContextMenu::slotScale(int scale)
{
    qDebug("scale : %d", scale);

    ((MainWindow *)this->parent())->scale(scale);
}

void ContextMenu::slotController(int index)
{
    qDebug("controller : %d", index);

    MainWindow *win = ((MainWindow *)this->parent());
    win->openController(index);
}

void ContextMenu::slotShell()
{
    qDebug("SDB shell");

    // TODO: path
    QString command = "/usr/bin/gnome-terminal";
    QStringList arguments;

    QString sdbPath = "~/tizen-sdk/tools/sdb";
    arguments << "-x" << sdbPath << "shell";

    QProcess *terminal = new QProcess(this);
    terminal->start(command, arguments);
}

void ContextMenu::slotAbout()
{
    qDebug("about");

    AboutDialog dialog((QWidget *)this->parent());
    dialog.exec();
}

void ContextMenu::slotForceClose()
{
    qDebug("force close");

    QMessageBox *msg = new QMessageBox();
    QMessageBox::StandardButton *reply = new QMessageBox::StandardButton();
    *reply = msg->question((QWidget *)this->parent(), "Emulator",
        "If you force stop an emulator, it may cause some problems.\n"
        "Are you sure you want to continue?",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::Yes);

    if (*reply == QMessageBox::Yes) {
        qDebug() << "exit!";
        /* force close */
        shutdown_qemu_gracefully();
//        MainWindow *win = (MainWindow *)this->parent();
//        win->~MainWindow();
    } else {
        qDebug() << "cancel";
    }

/*
    QMessageBox::StandardButton reply;
    reply = QMessageBox::question((QWidget *)this->parent(), "Emulator",
        "If you force stop an emulator, it may cause some problems.\n"
        "Are you sure you want to continue?", QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);

    if (reply == QMessageBox::Yes) {
        qDebug() << "exit!";

        QApplication::exit(-1);
    } else {
        qDebug() << "cancel";
    }
*/
}

void ContextMenu::slotPwkeyRelease()
{
    do_hw_key_event(KEY_RELEASED, HARD_KEY_POWER);
}

void ContextMenu::slotClose()
{
    qDebug("close");
    do_hw_key_event(KEY_PRESSED, HARD_KEY_POWER);

    this->longPressTimer->setInterval(CLOSE_POWER_KEY_INTERVAL);
    this->longPressTimer->setSingleShot(true);
    connect(longPressTimer, SIGNAL(timeout()), this, SLOT(slotPwkeyRelease()));
    this->longPressTimer->start();
}

ContextMenu::~ContextMenu()
{
    qDebug("destroy menu");
}
