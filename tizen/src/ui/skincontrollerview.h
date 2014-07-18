#ifndef SKINCONTROLLERVIEW_H
#define SKINCONTROLLERVIEW_H

#include "skinview.h"

class SkinControllerView : public QGraphicsView
{
public:
    SkinControllerView(QGraphicsScene *scene, QWidget *parent = 0);
    ~SkinControllerView();

protected:
    void resizeEvent(QResizeEvent *event);

private:
    void createItems();
};

#endif // SKINCONTROLLERVIEW_H
