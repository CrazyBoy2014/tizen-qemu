#include <QtWidgets>

#include "skinview.h"
#include "mainwindow.h"
#include "skinkeyitem.h"

SkinView::SkinView(QGraphicsScene *scene, QWidget *parent) :
    QGraphicsView(scene, parent)
{
    setStyleSheet("border-style: none");

    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setAlignment(Qt::AlignLeft | Qt::AlignTop);

    grabWinPos = QPoint(-1, -1);
    grabPos = QPoint(-1, -1);

    createItems();
}

void SkinView::createItems()
{
    MainWindow *win = ((MainWindow *)this->parent());
    SkinLayout *layout = win->uiInfo->getLayout();
    if (layout == NULL) {
        layout = win->uiInfo->layoutList.at(0);
    }

    /* bezel */
    SkinBezelItem *bezelItem = new SkinBezelItem(layout->skinImg[SkinLayout::normal]);
    scene()->addItem(bezelItem);

    /* HW keys */
    QList<HardwareKey *> keyList = layout->keyList;

    HardwareKey *hwKey = NULL;
    for (int i = 0; i < keyList.count(); i++) {
        hwKey = keyList.at(i);
        if (hwKey != NULL) {
            new SkinKeyItem(layout->skinImg[SkinLayout::pressed].copy(hwKey->region),
                    hwKey, bezelItem);
        }
    }
}

void SkinView::rotate()
{
    scene()->clear();
    createItems();

    adjustSize();
}

void SkinView::resizeEvent(QResizeEvent *event)
{
    Q_UNUSED(event)

    qDebug("resize skin view");

    MainWindow *win = ((MainWindow *)this->parent());

    /* geometry */
    const int width = win->uiInfo->getLayoutSize().width();
    const int height = win->uiInfo->getLayoutSize().height();
    setGeometry(0, 0, width, height);

    /* scaling */
    const qreal sx = win->getUIState()->getScaleFactor();
    const qreal sy = win->getUIState()->getScaleFactor();
    QTransform transform(sx, 0, 0, 0, sy, 0, 0, 0, 1);
    setTransform(transform);

    //QGraphicsView::resizeEvent(event);
}

void SkinView::mousePressEvent(QMouseEvent *event)
{
    //qDebug("pressed %dx%d", event->x(), event->y());

    if (event->button() == Qt::LeftButton) {
        //qDebug("grab");

        QWidget *win = ((QWidget *) this->parent());
        grabWinPos = win->pos();
        grabPos = event->globalPos();
    }

    QGraphicsView::mousePressEvent(event);
}

void SkinView::mouseReleaseEvent(QMouseEvent *event)
{
    //qDebug("released %dx%d", event->x(), event->y());

    if (event->button() == Qt::LeftButton) {
        //qDebug("unloose");

        grabPos = QPoint(-1, -1);
    }

    QGraphicsView::mouseReleaseEvent(event);
}

void SkinView::mouseMoveEvent(QMouseEvent *event)
{
    QWidget *win = ((QWidget *)this->parent());

    if (grabPos != QPoint(-1, -1)) {
        win->move(grabWinPos + (event->globalPos() - grabPos));
    }

    QGraphicsView::mouseMoveEvent(event);
}

void SkinView::autoKeyRelease(void)
{
    while (!this->keyCodeList.isEmpty()) {
        qDebug() << "auto release scancode: " << this->keyCodeList.last();
        do_qt_keyboard_key_event(KEY_RELEASED, this->keyCodeList.last());
        this->keyCodeList.removeLast();
    }

#if 0
    clear_finger_slot(false);
    qDebug() << "disable multi-touch";
#endif
}

void SkinView::focusOutEvent(QFocusEvent *event)
{
    qDebug() << "focus out!";
    this->autoKeyRelease();
}

bool SkinView::isSpecialKey(QKeyEvent *event)
{
    if (event->modifiers() == Qt::NoModifier) {
        switch(event->key()) {
            case Qt::Key_PageDown:
            case Qt::Key_PageUp:
            case Qt::Key_Home:
            case Qt::Key_End:
            case Qt::Key_Insert:
            case Qt::Key_Delete:
                return true;
            default:
                break;
        }
    }

    return false;
}

void SkinView::keyPressEvent(QKeyEvent *event)
{
    qDebug() << "key pressed :" << event->key() << event->text() << event->nativeScanCode() << event->modifiers();

#if 0
    /* TODO: multi-touch */
    if (get_emul_max_touch_point() > 1) {
        /* multi-touch checking */
        if (event->modifiers() == (Qt::ShiftModifier|Qt::ControlModifier)) {
            get_emul_multi_touch_state()->multitouch_enable = 2;
            /* add a finger before start the multi-touch processing
            if already exist the pressed touch in display */
            qDebug() << "enable multi-touch = mode 2";
        } else if (event->modifiers() == Qt::ShiftModifier ||
            event->modifiers() == Qt::ControlModifier) {
            get_emul_multi_touch_state()->multitouch_enable = 1;
            qDebug() << "enable multi-touch = mode 1";
        }
    }
#endif

    if (event->key() == Qt::Key_NumLock) {
        set_emul_num_lock_state(get_emul_num_lock_state() ^ 1); //toggle
        return;
    } else if (event->key() == Qt::Key_CapsLock) {
        set_emul_caps_lock_state(get_emul_caps_lock_state() ^ 1); //toggle
        return;
    }

    int caps_lock = -1;
    int num_lock = -1;

    caps_lock = get_host_lock_key_state(HOST_CAPSLOCK_KEY);
    num_lock = get_host_lock_key_state(HOST_NUMLOCK_KEY);

    if (caps_lock != -1 && get_emul_caps_lock_state() != caps_lock) {
        virtio_keyboard_event(58);
        virtio_keyboard_event(58 | 0x80);
        set_emul_caps_lock_state(get_emul_caps_lock_state() ^ 1);
        qDebug() << "qemu CapsLock state was synchronized with host key value (" <<
            get_emul_caps_lock_state() << ")";
    }
    if (num_lock != -1 && get_emul_num_lock_state() != num_lock) {
        virtio_keyboard_event(69);
        virtio_keyboard_event(69 | 0x80);
        set_emul_num_lock_state(get_emul_num_lock_state() ^ 1);
        qDebug() << "qemu NumLock state was synchronized with host key value (" <<
            get_emul_num_lock_state() << ")";
    }

    if (this->isSpecialKey(event)) {
        virtio_keyboard_event(224);
    }

    /* for auto release */
    this->keyCodeList.append(event->nativeScanCode());

    do_qt_keyboard_key_event(KEY_PRESSED, event->nativeScanCode());
}

void SkinView::keyReleaseEvent(QKeyEvent *event)
{
    qDebug() << "key released :" <<  event->key() << event->text() << event->nativeScanCode() << event->modifiers();

#if 0
    /* TODO: multi-touch */
    if (event->key() == Qt::Key_Shift && event->modifiers() == Qt::ControlModifier) {
        get_emul_multi_touch_state()->multitouch_enable = 1;
        qDebug() << "enabled multi-touch = mode 1";
    } else if (event->key() == Qt::Key_Shift || event->key() == Qt::Key_Control) {
        clear_finger_slot(false);
        qDebug() << "disable multi-touch";
    }
#endif

    if (event->key() == Qt::Key_NumLock || event->key() == Qt::Key_CapsLock) {
        return;
    }

    if (this->isSpecialKey(event)) {
        virtio_keyboard_event(224);
    }

    do_qt_keyboard_key_event(KEY_RELEASED, event->nativeScanCode());

    /* remove keycode from list */
    this->keyCodeList.removeOne(event->nativeScanCode());
}

SkinView::~SkinView()
{
    qDebug("destroy skin view");
}
