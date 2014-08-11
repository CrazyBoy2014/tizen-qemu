#include <QtWidgets>

#include "displaywidget.h"
#include "mainwindow.h"

uint32_t qt5_window_width = 0;
uint32_t qt5_window_height = 0;
int qt5_window_angle = 0;

DisplayWidget::DisplayWidget(QSize resolution, QGLContext *context, QWidget *parent) :
    QGLWidget(context, parent)
{
    /* initialize */
    // TODO: compare display region with resolution
    this->resolution = resolution;

    MainWindow *win = ((MainWindow *)this->parent()->parent());
    rotateAngle = win->getUIState()->formAngle;
    scaleFactor = win->getUIState()->getScaleFactor();

    //setAutoFillBackground(false);

    setAutoBufferSwap(false);
}

void DisplayWidget::initializeGL()
{
    qDebug("initialize GL");
}

void DisplayWidget::rotate(int angle)
{
    qDebug("display rotate : %d", angle);

    rotateAngle = angle;

    qt5_window_angle = angle;

    /* adjustSize() doesn't work */
    resize(0, 0);

    repaint();
}

void DisplayWidget::scale(int scale)
{
    qDebug("display scale : %d", scale);

    scaleFactor = ((qreal)scale) / 100;

    /* adjustSize() doesn't work */
    resize(0, 0);

    repaint();
}

void DisplayWidget::paintEvent(QPaintEvent *event)
{
    /*
     * We offload rendering to separate thread, this must be
     * a no-op, see: http://qt-project.org/doc/qt-5/QGLWidget.html:
     * "3. Using QPainter to draw into a QGLWidget in a thread"
     */
}

void DisplayWidget::resizeEvent(QResizeEvent *event)
{
    /*
     * We offload rendering to separate thread, this must be
     * a no-op, see: http://qt-project.org/doc/qt-5/QGLWidget.html:
     * "3. Using QPainter to draw into a QGLWidget in a thread"
     */

    qDebug("resize display");

    //QGLWidget::resizeEvent(event); /* initializeGL */

    MainWindow *win = ((MainWindow *)this->parent()->parent());
    SkinForm *form = win->uiInfo->getForm();

    const qreal sx = scaleFactor;
    const qreal sy = scaleFactor;

    setGeometry(form->displayRegion.x() * sx,
                form->displayRegion.y() * sy,
                form->displayRegion.width() * sx,
                form->displayRegion.height() * sy);

    qt5_window_width = width();
    qt5_window_height = height();

    qt5_graphic_hw_invalidate();
}

void DisplayWidget::sendTouchEvent(int eventType, int clientX, int clientY)
{
    int xx = clientX / scaleFactor;
    int yy = clientY / scaleFactor;
    int absX = xx;
    int absY = yy;

    /* TODO: x*cos(rad)-y*sin(rad) */
    switch(rotateAngle) {
    case 90: /* Reverse Landscape */
        absX = yy;
        absY = resolution.height() - xx;
        break;
    case 180: /* Reverse Portrait */
        absX = resolution.width() - xx;
        absY = resolution.height() - yy;
        break;
    case 270: /* Landscape */
        absX = resolution.width() - yy;
        absY = xx;
        break;
    case 0:
    default:
        break;
    }

    do_mouse_event(0, eventType, clientX, clientY, absX, absY, 0);
}

void DisplayWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        isDragging = true;

        sendTouchEvent(TOUCH_PRESS, event->x(), event->y());
    }
}

void DisplayWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        if (isDragging) {
            isDragging = false;
        }

        sendTouchEvent(TOUCH_RELEASE, event->x(), event->y());
    }
}

void DisplayWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (isDragging == true) {
        int event_type = TOUCH_PRESS;
        int clientX = event->x();
        int clientY = event->y();

        if (clientX < 0) {
            event_type = TOUCH_RELEASE;
            clientX = 0;
            isDragging = false;
        } else if (clientX >= width()) {
            event_type = TOUCH_RELEASE;
            clientX = width() - 1;
            isDragging = false;
        }

        if (clientY < 0) {
            event_type = TOUCH_RELEASE;
            clientY = 0;
            isDragging = false;
        } else if (clientY >= height()) {
            event_type = TOUCH_RELEASE;
            clientY = height() - 1;
            isDragging = false;
        }

        sendTouchEvent(event_type, clientX, clientY);
    }
}

/*
void DisplayWidget::keyPressEvent(QKeyEvent *event)
{
    qDebug("key pressed : %d", event->key());
}

void DisplayWidget::keyReleaseEvent(QKeyEvent *event)
{
    qDebug("key released : %d", event->key());
}
*/

DisplayWidget::~DisplayWidget()
{
    qDebug("destory display");
}
