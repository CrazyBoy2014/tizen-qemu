#ifndef SCREENSHOTIMAGE_H
#define SCREENSHOTIMAGE_H

#include <QtWidgets>

class ScreenshotView: public QGraphicsView {

public:
    ScreenshotView(QGraphicsScene *scene, QWidget* parent);
    ~ScreenshotView();

protected:
    void mouseMoveEvent(QMouseEvent *event);

};
#endif
