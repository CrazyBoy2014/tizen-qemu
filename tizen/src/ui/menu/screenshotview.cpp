#include "screenshotview.h"
#include "screenshot.h"

ScreenshotView::ScreenshotView(QGraphicsScene *scene, QWidget* parent) :
        QGraphicsView(scene, parent) {
}

void ScreenshotView::mouseMoveEvent(QMouseEvent *event) {
    QPointF fixedPos = this->mapToScene(event->pos());
    if (scene()->sceneRect().contains(fixedPos)) {
        QPixmap pixmap = QPixmap();
        //QRgb rgbval = pixmap.toImage().pixel(fixedPos.x(), fixedPos.y());
        Screenshot *screenshot = ((Screenshot *) this->parent());
        screenshot->setStatusBar(fixedPos.x(), fixedPos.y());
    }
}

ScreenshotView::~ScreenshotView() {
}
