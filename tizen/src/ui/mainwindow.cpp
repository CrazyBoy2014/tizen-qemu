#include <QtWidgets>

#include "mainwindow.h"
#include "displaywidget.h"
#include "skinlayout.h"
#include "skincontrollerview.h"

#ifdef CONFIG_MARU
extern "C" void shutdown_qemu_gracefully(void);
#endif

QOpenGLContext *qt5GLContext = NULL;
QSurfaceFormat qt5GLFormat;

DisplaySwapper::DisplaySwapper(QGLContext* context, QObject* parent)
: QObject(parent),
  context(context),
  swapping(false)
{
}

void DisplaySwapper::lock()
{
    m.lock();

    while (swapping) {
        c.wait(&m);
    }

    m.unlock();
}

void DisplaySwapper::unlock()
{
    swapping = true;
}

void DisplaySwapper::swapBuffers()
{
    context->makeCurrent();
    context->swapBuffers();
    context->doneCurrent();

    context->moveToThread(qApp->thread());

    m.lock();
    swapping = false;
    m.unlock();

    c.wakeAll();
}

MainWindow::MainWindow(UIInformation *uiInfo, QWidget *parent) :
    QWidget(parent)
{
    label = new QLabel();
    label->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    label->setAlignment(Qt::AlignCenter);
    label->setFixedSize(720 / 2, 1280 / 2);

    /* initialize */
    this->uiInfo = uiInfo;

    popupMenu = NULL;
    skinView = NULL;
    display = NULL;
    conView = NULL;

    /* windowing */
    setWindowTitle("Emulator");
    // TODO: app icon

    //setStyleSheet("background:transparent;");
    //setAttribute(Qt::WA_TranslucentBackground);
    //setWindowFlags(Qt::FramelessWindowHint);

    QHBoxLayout *winLayout = new QHBoxLayout(this);
    winLayout->setMargin(0);
    winLayout->setSpacing(0);

    /* scene */
    QGraphicsScene* skinScene = new QGraphicsScene(this);
    //item->setFlags(QGraphicsItem::ItemIsMovable);
    //item->setAttribute(Qt::WA_Hover);

    /* view */
    skinView = new SkinView(skinScene, this);
    skinView->setStyleSheet("background: transparent");
    skinView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    skinView->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    //view->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum);
    winLayout->addWidget(skinView);

    /* TODO */
    if (uiInfo->controllerList.count() > 0) {
        QGraphicsScene *conScene = new QGraphicsScene(this);
        conView = new SkinControllerView(conScene, this);
        conView->setStyleSheet("background: transparent");
        conView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        conView->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        conView->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum);
        winLayout->addWidget(conView);
    }

    QGLContext *wrapperContext = QGLContext::fromOpenGLContext(qt5GLContext);

    /*
     * Qt5 bug, wrapperContext->requestedFormat() doesn't return
     * originating format, it returns actual format, this may result
     * in wrong OpenGL context version here.
     */

    QGLFormat format = QGLFormat::fromSurfaceFormat(qt5GLFormat);

    /*
     * Qt5 bug, format set here doesn't always have effect, must
     * set it after QGLWidget is created.
     */
    QGLContext *context = new QGLContext(format);

    /* display */
    display = new DisplayWidget(uiInfo->resolution, context, skinView);

    context->setFormat(format);

    context->create(wrapperContext);

    /* popup menu */
    popupMenu = new ContextMenu(this);

    setContextMenuPolicy(Qt::CustomContextMenu);
    connect(this, SIGNAL(customContextMenuRequested(const QPoint&)),
            SLOT(showContextMenu(const QPoint&)));

    swapperThread = new QThread(this);

    swapper = new DisplaySwapper(context);
    swapper->moveToThread(swapperThread);
    connect(swapperThread, &QThread::finished, swapper, &QObject::deleteLater);

    swapperThread->start();
}

QLabel *MainWindow::getLabel()
{
    return label;
}

void MainWindow::makeCurrent(bool value)
{
    if (value) {
        swapper->lock();
        display->makeCurrent();
    } else {
        display->doneCurrent();
        swapper->unlock();
        display->context()->moveToThread(swapperThread);
        QMetaObject::invokeMethod(swapper, "swapBuffers", Qt::QueuedConnection);
    }
}

void MainWindow::showContextMenu(const QPoint& pos)
{
    QPoint globalPos = this->mapToGlobal(pos);
    // for QAbstractScrollArea and derived classes you would use:
    // QPoint globalPos = myWidget->viewport()->mapToGlobal(pos);

    QAction* selectedItem = popupMenu->exec(globalPos);
    if (selectedItem) {
        //qDebug("%s", selectedItem->text().toLocal8Bit().data());
    } else {
        qDebug("do nothing");
    }
}

UIState *MainWindow::getUIState()
{
    return &(uiInfo->uiState);
}

void MainWindow::rotate(int angle)
{
    qDebug("window rotate : %d", angle);

    getUIState()->layoutAngle = angle;

    skinView->rotate();
    display->rotate(getUIState()->layoutAngle);
}

void MainWindow::scale(int scale)
{
    qDebug("window scale : %d", scale);

    getUIState()->layoutScale = scale;

    skinView->adjustSize();
    display->scale(getUIState()->layoutScale);
}

void MainWindow::updateSkin() // TODO: temp
{
    setRegion(uiInfo->getLayout()->skinImg[SkinLayout::normal]);
}

void MainWindow::setRegion(QImage baseImage)
{
    qDebug("set region");

    // TODO: remove border

    QImage region = baseImage.createAlphaMask().scaled(
                baseImage.width() * getUIState()->getScaleFactor(),
                baseImage.height() * getUIState()->getScaleFactor());

    setMask(QRegion(QBitmap(QPixmap::fromImage(region))));
}

MainWindow::~MainWindow()
{
    qDebug("destory main window");

    swapperThread->quit();
    swapperThread->wait();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    int r = QMessageBox::warning(this,
                                 "Warning!",
                                 "Do you really want to quit this program?",
                                 QMessageBox::Yes | QMessageBox::Default,
                                 QMessageBox::No);
    if (r == QMessageBox::Yes) {
#ifdef CONFIG_MARU
        /* force close */
        shutdown_qemu_gracefully();
#endif
    } else {
        event->ignore();
    }
}
