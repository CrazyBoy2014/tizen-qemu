#ifndef SKINVIEW_H
#define SKINVIEW_H

#include <QGraphicsView>

class SkinView : public QGraphicsView
{
public:
    SkinView(QGraphicsScene *scene, QWidget *parent = 0);
    ~SkinView();

    void rotate();

protected:
    void resizeEvent(QResizeEvent *event);

    void mousePressEvent(QMouseEvent *event);
    void mouseReleaseEvent(QMouseEvent *event);
    void mouseMoveEvent(QMouseEvent *event);
    void keyPressEvent(QKeyEvent *event);
    void keyReleaseEvent(QKeyEvent *event);

    QPoint grabWinPos;
    QPoint grabPos;

private:
    void createItems();
};

#endif // SKINVIEW_H
