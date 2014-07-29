#include <QtWidgets>

#include "displaywidget.h"
#include "mainwindow.h"

extern "C" {
void do_mouse_event(int button_type, int event_type,
    int origin_x, int origin_y, int x, int y, int z);
}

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
    rotateAngle = win->getUIState()->layoutAngle;
    scaleFactor = win->getUIState()->getScaleFactor();
    elapsed = 0;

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
}

void DisplayWidget::resizeEvent(QResizeEvent *event)
{
    qDebug("resize display");

    //QGLWidget::resizeEvent(event); /* initializeGL */

    MainWindow *win = ((MainWindow *)this->parent()->parent());
    SkinLayout *layout = win->uiInfo->getLayout();
    if (layout == NULL) {
        layout = win->uiInfo->layoutList.at(0);
    }

    const qreal sx = scaleFactor;
    const qreal sy = scaleFactor;

    setGeometry(layout->displayRegion.x() * sx,
                layout->displayRegion.y() * sy,
                layout->displayRegion.width() * sx,
                layout->displayRegion.height() * sy);

    qt5_window_width = width();
    qt5_window_height = height();
}

void DisplayWidget::mousePressEvent(QMouseEvent *event)
{
    do_mouse_event(0, 1, event->x(), event->y(),
        event->x() / scaleFactor, event->y() / scaleFactor, 0);
}

void DisplayWidget::mouseReleaseEvent(QMouseEvent *event)
{
    do_mouse_event(0, 2, event->x(), event->y(),
        event->x() / scaleFactor, event->y() / scaleFactor, 0);
}

void DisplayWidget::mouseMoveEvent(QMouseEvent *event)
{
    /* do nothing */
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
