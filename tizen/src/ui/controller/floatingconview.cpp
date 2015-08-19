/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
 * Sangho Park <sangho1206.park@samsung.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA 02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

#include "floatingconview.h"
#include "mainwindow.h"
#include "skinkeyitem.h"
#include "controller/generalpurposecon.h"

#define DOCKABLE_AREA_WIDTH 30

FloatingConView::FloatingConView(ControllerForm *conForm, QGraphicsScene *scene, QWidget *parent)
    : QGraphicsView(scene, parent)
{
    this->parent = (FloatingController *)parent;

    setStyleSheet("background: transparent");
    setStyleSheet("border-style: none");

    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setAlignment(Qt::AlignLeft | Qt::AlignTop);

    conPos = QPoint(-1, -1);
    grabPos = QPoint(-1, -1);
    rubberBand = new QRubberBand(QRubberBand::Rectangle, NULL);

    createItems(conForm);
}

void FloatingConView::createItems(ControllerForm *conForm)
{
    /* bezel */
    bezelItem = new SkinBezelItem(conForm->conImg[ControllerForm::normal]);
    scene()->addItem(bezelItem);

    /* HW keys */
    keyList = conForm->keyList;

    if (conForm->isGeneralPurpose() == false) {
        HardwareKey *hwKey = NULL;
        for (int i = 0; i < keyList.count(); i++) {
            hwKey = keyList.at(i);
            if (hwKey != NULL) {
                new SkinKeyItem(bezelItem, hwKey,
                    conForm->conImg[ControllerForm::pressed].copy(hwKey->getRegion()),
                    conForm->getHoverType());
            }
        }
    } else {
        GeneralPurposeCon *generalCon = new GeneralPurposeCon(this, keyList,
            QSize(conForm->centerRect.width(),
                conForm->centerRect.height() - (GPC_HEAD_SPACING + GPC_TAIL_SPACING)));

        QPoint topLeft = conForm->centerRect.topLeft();
            generalCon->move(topLeft.x(), topLeft.y() + GPC_HEAD_SPACING);
    }
}

void FloatingConView::resizeEvent(QResizeEvent *event)
{
    /* do nothing */

    QGraphicsView::resizeEvent(event);
}

int FloatingConView::isDockable(QWidget *object, QWidget *subject)
{
    const int heightOneThird = object->size().height() / 3;

    /* MainWindow */
    QRect rectDockableRC(object->pos().x() + object->size().width() - 1,
        object->pos().y() + heightOneThird,
        DOCKABLE_AREA_WIDTH,
        heightOneThird);

    QRect rectDockableRT(object->pos().x() + object->size().width() - 1,
            object->pos().y(),
            DOCKABLE_AREA_WIDTH,
            heightOneThird);

    QRect rectDockableRB(object->pos().x() + object->size().width() - 1,
            object->pos().y() + (heightOneThird * 2),
            DOCKABLE_AREA_WIDTH,
            heightOneThird);

    /* ControllerWidget */
    QRect rectTarget(subject->pos().x() - 1,
        subject->pos().y(),
        DOCKABLE_AREA_WIDTH,
        subject->size().height());

    // TODO: define recursive function
    QRect interRC = rectTarget.intersected(rectDockableRC);
    QRect interRT = rectTarget.intersected(rectDockableRT);
    QRect interRB = rectTarget.intersected(rectDockableRB);

    QRect *interBiggest = NULL;

    if ((interRC.width() * interRC.height()) < (interRT.width() * interRT.height())) {
        interBiggest = &interRT;
    } else {
        interBiggest = &interRC;
    }

    if ((interBiggest->width() * interBiggest->height()) < (interRB.width() * interRB.height())) {
        interBiggest = &interRB;
    }

    if (interBiggest != NULL &&
        interBiggest->isNull() == false && interBiggest->isEmpty() == false) {
        if (interBiggest == &interRC) {
            return Qt::AlignRight | Qt::AlignCenter;
        } else if (interBiggest == &interRT) {
            return Qt::AlignRight | Qt::AlignTop;
        } else if (interBiggest == &interRB) {
            return Qt::AlignRight | Qt::AlignBottom;
        }
    }

    return -1;
}

void FloatingConView::mousePressEvent(QMouseEvent *event)
{
    QGraphicsView::mousePressEvent(event);

    if (bezelItem->isHWKeyHandling() == true) {
        /* do nothing */
        return;
    }

    if (event->button() == Qt::LeftButton) {
        grabPos = event->globalPos();
        conPos = parent->pos();
    }
}

void FloatingConView::mouseReleaseEvent(QMouseEvent *event)
{
    QGraphicsView::mouseReleaseEvent(event);

    if (bezelItem->isHWKeyHandling() == true) {
        /* do nothing */
        return;
    }

    if (event->button() == Qt::LeftButton) {
        grabPos = QPoint(-1, -1);
        if (rubberBand != NULL) {
            rubberBand->hide();
        }
    }

    const FloatingController *con = parent;
    MainWindow *win = ((MainWindow *)con->parent());

    int dockPos = isDockable((QWidget *)win, (QWidget *)parent);
    if (dockPos != -1) {
        /* toggle */
        win->openController(win->getUIState()->conState.conFormIndex, dockPos);
        return;
    }
}

void FloatingConView::mouseMoveEvent(QMouseEvent *event)
{
    QGraphicsView::mouseMoveEvent(event);

    if (bezelItem->isHWKeyHandling() == true) {
        /* do nothing */
        return;
    }

    if (grabPos != QPoint(-1, -1)) {
        /* draw guide for dockable position */
        const FloatingController *con = parent;
        MainWindow *win = ((MainWindow *)con->parent());

        if (rubberBand != NULL) {
            int dockPos = isDockable((QWidget *)win, (QWidget *)con);
            if (dockPos != -1) {
                int vShift = 0;

                if (win->size().height() > size().height()) {
                    if (dockPos & Qt::AlignCenter) {
                        vShift = (win->size().height() / 2) - (size().height() / 2);
                    } else if (dockPos & Qt::AlignBottom) {
                        vShift = win->size().height() - size().height();
                    }
                }

                QPoint rubberPos(win->pos().x() + win->size().width(),
                    win->pos().y() + vShift);
                rubberBand->setGeometry(QRect(rubberPos, size()));
                rubberBand->show();
            } else {
                rubberBand->hide();
            }
        }

        parent->move(conPos + (event->globalPos() - grabPos));
    }
}

/* override */
void FloatingConView::focusInEvent(QFocusEvent *event)
{
    const FloatingController *con = parent;
    MainWindow *win = ((MainWindow *)con->parent());
    win->activateWindow();
}

QList<HardwareKey *> FloatingConView::getKeyList()
{
    return keyList;
}

FloatingConView::~FloatingConView()
{
    qDebug("destroy floating controller view");

    if (rubberBand != NULL) {
        rubberBand->close();
        delete rubberBand;
        rubberBand = NULL;
    }
}
