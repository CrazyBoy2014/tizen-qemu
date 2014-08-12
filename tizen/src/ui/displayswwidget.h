#ifndef DISPLAYSWWIDGET_H
#define DISPLAYSWWIDGET_H

#include "displaybase.h"
#include <QLabel>

class DisplaySWWidget : public QLabel,
                        public DisplayBase
{
    Q_OBJECT

public:
    DisplaySWWidget(QSize resolution, QWidget *parent = 0);
    ~DisplaySWWidget();

protected:
    void paintEvent(QPaintEvent *event);
    void resizeEvent(QResizeEvent *event);

    void mousePressEvent(QMouseEvent *event);
    void mouseReleaseEvent(QMouseEvent *event);
    void mouseMoveEvent(QMouseEvent *event);
};

#endif // DISPLAYSWWIDGET_H
