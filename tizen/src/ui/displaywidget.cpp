#include <QtWidgets>

#include "displaywidget.h"
#include "mainwindow.h"

extern "C" {
void do_mouse_event(int button_type, int event_type,
    int origin_x, int origin_y, int x, int y, int z);
}

DisplayWidget::DisplayWidget(QSize resolution, QWidget *parent) :
    QGLWidget(QGLFormat(QGL::SampleBuffers), parent)
{
    /* initialize */
    // TODO: compare display region with resolution
    this->resolution = resolution;

    MainWindow *win = ((MainWindow *)this->parent()->parent());
    rotateAngle = win->getUIState()->layoutAngle;
    scaleFactor = win->getUIState()->getScaleFactor();
    elapsed = 0;

    //setAutoFillBackground(false);
}

void DisplayWidget::initializeGL()
{
    qDebug("initialize GL");

    QTimer *timer = new QTimer(this);
    connect(timer, SIGNAL(timeout()), this, SLOT(update()));
    timer->start(300);
}

void DisplayWidget::update()
{
    elapsed += 100;
    repaint();
}

void DisplayWidget::paintEvent(QPaintEvent *event)
{
    /* temporary */

    QPainter painter;
    painter.begin(this);
    painter.setRenderHint(QPainter::Antialiasing);

    painter.fillRect(event->rect(), QBrush(QColor(255, 255, 255)));
    painter.translate(size().width() / 2, size().height() / 2);

    painter.scale(scaleFactor, scaleFactor);
    painter.rotate(rotateAngle);

    /* drawing */
    painter.save();
    painter.rotate(elapsed * 0.030);

    for (int i = 0; i < 11; ++i) {
        painter.rotate(30);
        qreal circleRadius = 20;
        painter.drawEllipse(QRect(120, -circleRadius, circleRadius * 2, circleRadius * 2));
    }
    painter.restore();

    painter.drawText(QRect(0, 0, 50, 50), Qt::AlignCenter, "Tizen");

    painter.end();
}

void DisplayWidget::rotate(int angle)
{
    qDebug("display rotate : %d", angle);

    rotateAngle = angle;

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

void DisplayWidget::resizeEvent(QResizeEvent *event)
{
    qDebug("resize display");

    QGLWidget::resizeEvent(event); /* initializeGL */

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
