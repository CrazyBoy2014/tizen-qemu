#include <QtWidgets>

#include "displayswwidget.h"

DisplaySWWidget::DisplaySWWidget(QSize resolution, QWidget *parent) :
    QLabel(parent),
    DisplayBase(resolution, this)
{
}

void DisplaySWWidget::paintEvent(QPaintEvent *event)
{
    QLabel::paintEvent(event);
    handlePaint(event);
}

void DisplaySWWidget::resizeEvent(QResizeEvent *event)
{
    QLabel::resizeEvent(event);
    handleResize(event);
}

void DisplaySWWidget::mousePressEvent(QMouseEvent *event)
{
    handleMousePress(event);
}

void DisplaySWWidget::mouseReleaseEvent(QMouseEvent *event)
{
    handleMouseRelease(event);
}

void DisplaySWWidget::mouseMoveEvent(QMouseEvent *event)
{
    handleMouseMove(event);
}

DisplaySWWidget::~DisplaySWWidget()
{
}
