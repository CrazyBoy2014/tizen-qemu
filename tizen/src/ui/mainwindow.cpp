#include "mainwindow.h"
#include "skinform.h"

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
    /* app icon */
    setWindowIcon(QIcon(QPixmap(":/icons/emulator_icon.ico")));

    //setStyleSheet("background:transparent;");
    //setAttribute(Qt::WA_TranslucentBackground);
    setWindowFlags(Qt::FramelessWindowHint);

    QHBoxLayout *winLayout = new QHBoxLayout(this);
    winLayout->setMargin(0);
    winLayout->setSpacing(0);

    /* scene */
    QGraphicsScene* skinScene = new QGraphicsScene(this);
    //skinScene->setBackgroundBrush(Qt::black);

    /* view */
    skinView = new SkinView(skinScene, this);
    winLayout->addWidget(skinView);

#if 0
    // TODO: docked controller
    QGraphicsScene *conScene = new QGraphicsScene(this);
    conView = new SkinControllerView(conScene, this);
    conView->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum);
    winLayout->addWidget(conView);
#endif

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

    /* swapper */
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
    QAction* selectedItem = 0;
    popupMenu->popup(mapToGlobal(pos), selectedItem);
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

ControllerWidget *MainWindow::getController()
{
    return getUIState()->activatedCon;
}

void MainWindow::openController(int index)
{
    qDebug("open controller %d", index);

    closeController();

    if (uiInfo->controllerList.count() <= index) {
        qWarning("controller index out of range");
        return;
    }

    ControllerForm *conForm = uiInfo->controllerList.at(index);
    QAction *action = (QAction *)popupMenu->getControllerMapper()->mapping(index);
    getUIState()->activatedCon = new ControllerWidget(conForm, action, this);

    QPoint globalPos = mapToGlobal(QPoint(0, 0));
    getUIState()->activatedCon->move(globalPos.x() + size().width(), globalPos.y());
    getUIState()->activatedCon->show();
}

void MainWindow::closeController()
{
    if (getUIState()->activatedCon != NULL) {
        qDebug("close controller");

        getUIState()->activatedCon->close();
    }
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    qDebug("resize main window");

    resize(uiInfo->getFormSize().width(),
        uiInfo->getFormSize().height());

    SkinForm *form = uiInfo->getForm();
    if (form != NULL) {
        setRegion(form->skinImg[SkinForm::normal]);
    }
}

void MainWindow::rotate(int angle)
{
    qDebug("window rotate : %d", angle);

    getUIState()->formAngle = angle;

    skinView->rotate();
    display->rotate(getUIState()->formAngle);

    adjustSize();
}

void MainWindow::scale(int scale)
{
    qDebug("window scale : %d", scale);

    getUIState()->formScale = scale;

    skinView->adjustSize();
    display->scale(getUIState()->formScale);

    adjustSize();
}

void MainWindow::updateSkin() // TODO: temp
{
}

void MainWindow::setRegion(QImage baseImage)
{
    //qDebug("set region");

    if (baseImage.isNull() == true) {
        qWarning("invalid image for region");
        return;
    }

    QImage region = baseImage.createAlphaMask().scaled(
                baseImage.width() * getUIState()->getScaleFactor(),
                baseImage.height() * getUIState()->getScaleFactor());
    setMask(QRegion(QBitmap::fromImage(region)));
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
        /* force close */
        shutdown_qemu_gracefully();
    } else {
        event->ignore();
    }
}
