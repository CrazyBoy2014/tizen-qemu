#ifndef DISPLAYGLWIDGET_H
#define DISPLAYGLWIDGET_H

#include "displaybase.h"
#include <QGLWidget>

class DisplayGLWidget : public QGLWidget,
                        public DisplayBase
{
    Q_OBJECT

public:
    DisplayGLWidget(QSize resolution, QGLContext *context, QWidget *parent = 0);
    ~DisplayGLWidget();

protected:
    void initializeGL();

    void paintEvent(QPaintEvent *event);
    void resizeEvent(QResizeEvent *event);

    void mousePressEvent(QMouseEvent *event);
    void mouseReleaseEvent(QMouseEvent *event);
    void mouseMoveEvent(QMouseEvent *event);
};

#endif // DISPLAYGLWIDGET_H
