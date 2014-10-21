#include "screenshotview.h"
#include "screenshot.h"

ScreenshotView::ScreenshotView(QGraphicsScene *scene, QWidget* parent) :
        QGraphicsView(scene, parent) {
    width = 0;
    height = 0;
}

void ScreenshotView::setWidthHeight(int width, int height) {
    this->width = width;
    this->height = height;
}

void ScreenshotView::mouseMoveEvent(QMouseEvent *event) {
    QPointF fixedPos = this->mapToScene(event->pos());
    if (scene()->sceneRect().contains(fixedPos)) {
        QPixmap pixmap = QPixmap();
        //QRgb rgbval = pixmap.toImage().pixel(fixedPos.x(), fixedPos.y());
        Screenshot *screenshot = ((Screenshot *) this->parent());
        screenshot->setStatusBar("x: " + QString::number(fixedPos.x()) + ", y:" + QString::number(fixedPos.y())
                                + " (Resolution: " +  QString::number(width) + "x" + QString::number(height)
                                + ", " + qPrintable(screenshot->getRatio()) + ")");
    }
}

ScreenshotView::~ScreenshotView() {
}
