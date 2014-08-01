#ifndef SKINCONTROLLERVIEW_H
#define SKINCONTROLLERVIEW_H

#include "skinview.h"
#include "controllerlayout.h"

class SkinControllerView : public QGraphicsView
{
public:
    SkinControllerView(ControllerLayout *conLayout, QGraphicsScene *scene, QWidget *parent = 0);
    ~SkinControllerView();

protected:
    void resizeEvent(QResizeEvent *event);

    void mousePressEvent(QMouseEvent *event);
    void mouseReleaseEvent(QMouseEvent *event);
    void mouseMoveEvent(QMouseEvent *event);

    QPoint grabWinPos;
    QPoint grabPos;

private:
    void createItems(ControllerLayout *conLayout);
};

#endif // SKINCONTROLLERVIEW_H
