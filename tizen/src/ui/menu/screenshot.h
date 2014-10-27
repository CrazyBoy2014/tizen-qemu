#ifndef SCREENSHOT_H
#define SCREENSHOT_H

#include <QtWidgets>

class Screenshot: public QDialog {
Q_OBJECT

public:
    explicit Screenshot(QWidget *me, const QPixmap &screenshot);
    ~Screenshot();
    void setStatusBar(qreal posX, qreal poxY);
    int getSliderLevel();
    QString getRatio();

public slots:
    void refresh(const QPixmap &);

protected:
    void showEvent(QShowEvent *event);
    QGraphicsScene* scene;

private slots:
    bool save();
    void copy();
    void scaleChanged(int level);

private:
    void makeWidgets();
    void setImage();
    void setRatio(int level);
    void updateStatusBar();


    QString posX;
    QString posY;
    QGridLayout *gridlayout;
    QPixmap pixmap;
    QGraphicsView* view;
    int sliderLevel;
    QLabel *label;
    QSlider* slider;
    QPixmap screenshotPixmap;
    QToolBar *toolbar;

    QStatusBar *statusBar;
    QMenu *fileMenu;
    QMenu *editMenu;
    QMenu *helpMenu;
    QToolBar *toolBar;
    float ratio;
    QString ratioStr;
    QAction *saveAct;
    QAction *copyAct;
    QAction *refreshAct;
};

#endif
