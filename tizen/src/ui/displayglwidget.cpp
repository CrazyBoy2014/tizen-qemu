#include <QtWidgets>

#include "displayglwidget.h"

DisplayGLWidget::DisplayGLWidget(QSize resolution, QGLContext *context, QWidget *parent) :
    QGLWidget(context, parent),
    DisplayBase(resolution, this)
{
    setAutoBufferSwap(false);
}

void DisplayGLWidget::initializeGL()
{
    qDebug("initialize GL");
}

void DisplayGLWidget::paintEvent(QPaintEvent *event)
{
    /*
     * We offload rendering to separate thread, this must be
     * a no-op, see: http://qt-project.org/doc/qt-5/QGLWidget.html:
     * "3. Using QPainter to draw into a QGLWidget in a thread"
     */

    handlePaint(event);
}

void DisplayGLWidget::resizeEvent(QResizeEvent *event)
{
    /*
     * We offload rendering to separate thread, this must be
     * a no-op, see: http://qt-project.org/doc/qt-5/QGLWidget.html:
     * "3. Using QPainter to draw into a QGLWidget in a thread"
     */

    handleResize(event);
}

void DisplayGLWidget::mousePressEvent(QMouseEvent *event)
{
    handleMousePress(event);
}

void DisplayGLWidget::mouseReleaseEvent(QMouseEvent *event)
{
    handleMouseRelease(event);
}

void DisplayGLWidget::mouseMoveEvent(QMouseEvent *event)
{
    handleMouseMove(event);
}

DisplayGLWidget::~DisplayGLWidget()
{
}
