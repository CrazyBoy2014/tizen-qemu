#ifndef SCREENSHOTIMAGE_H
#define SCREENSHOTIMAGE_H

#include <QtWidgets>

class ScreenshotView: public QGraphicsView {

public:
    ScreenshotView(QGraphicsScene *scene, QWidget* parent);
    ~ScreenshotView();
    void setWidthHeight(int width, int height);

protected:
    void mouseMoveEvent(QMouseEvent *event);

private:
    int width;
    int height;

};
#endif
