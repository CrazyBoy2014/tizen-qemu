#ifndef DISPLAYBASE_H
#define DISPLAYBASE_H

#include <QWidget>

extern "C" {
void qt5_graphic_hw_invalidate(void);
}

enum {
    TOUCH_PRESS = 1,
    TOUCH_RELEASE = 2,
};

class DisplayBase
{
public:
    void rotate(int angle);
    void scale(int scale);

protected:
    DisplayBase(QSize resolution, QWidget *w);
    virtual ~DisplayBase();

    void setRotate(int angle);
    void setScale(int scale);

    void handlePaint(QPaintEvent *event);
    void handleResize(QResizeEvent *event);

    void handleMousePress(QMouseEvent *event);
    void handleMouseRelease(QMouseEvent *event);
    void handleMouseMove(QMouseEvent *event);

private:
    void sendTouchEvent(int eventType, int clientX, int clientY);

    QSize resolution;
    QWidget *w;
    int rotateAngle;
    qreal scaleFactor;

    bool isDragging;
};

#endif
