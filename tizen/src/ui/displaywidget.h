#ifndef DISPLAYWIDGET_H
#define DISPLAYWIDGET_H

#include <QGLWidget>

extern "C" {
void qt5_graphic_hw_invalidate(void);
}

enum {
    TOUCH_PRESS = 1,
    TOUCH_RELEASE = 2,
};

class DisplayWidget : public QGLWidget
{
    Q_OBJECT

public:
    DisplayWidget(QSize resolution, QGLContext *context, QWidget *parent = 0);
    ~DisplayWidget();

    void rotate(int angle);
    void scale(int scale);

protected:
    void initializeGL();

    void paintEvent(QPaintEvent *event);
    void resizeEvent(QResizeEvent *event);

    void mousePressEvent(QMouseEvent *event);
    void mouseReleaseEvent(QMouseEvent *event);
    void mouseMoveEvent(QMouseEvent *event);
    //void keyPressEvent(QKeyEvent *event);
    //void keyReleaseEvent(QKeyEvent *event);

    void sendTouchEvent(int eventType, int clientX, int clientY);

private:
    QSize resolution;
    int rotateAngle;
    qreal scaleFactor;

    bool isDragging;
};

#endif // DISPLAYWIDGET_H
