#ifndef DISPLAYWIDGET_H
#define DISPLAYWIDGET_H

#include <QGLWidget>

class DisplayWidget : public QGLWidget
{
    Q_OBJECT

public:
    DisplayWidget(QSize resolution, QWidget *parent = 0);
    ~DisplayWidget();

    void rotate(int angle);
    void scale(int scale);

public slots:
    void update();

protected:
    void initializeGL();

    void paintEvent(QPaintEvent *event);
    void resizeEvent(QResizeEvent *event);

    void mousePressEvent(QMouseEvent *event);
    void mouseReleaseEvent(QMouseEvent *event);
    void mouseMoveEvent(QMouseEvent *event);
    //void keyPressEvent(QKeyEvent *event);
    //void keyReleaseEvent(QKeyEvent *event);

private:
    QSize resolution;
    int rotateAngle;
    qreal scaleFactor;

    int elapsed;
};

#endif // DISPLAYWIDGET_H
