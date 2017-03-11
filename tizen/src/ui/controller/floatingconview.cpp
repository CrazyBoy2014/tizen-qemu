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
#include "resource/ui_strings.h"

#define DOCKABLE_AREA_WIDTH 30

FloatingConView::FloatingConView(QWidget *parent,
    ControllerForm *conForm, QGraphicsScene *scene) : SkinView(parent, scene)
{
    this->parent = (FloatingController *)parent;

    setStyleSheet("FloatingConView { background: transparent; border-style: none; }" +
        QString(STYLE_TOOLTIP));

    conPos = SKINVIEW_NULLITY_POSITION;
    rubberBand = new QRubberBand(QRubberBand::Rectangle, NULL);

    createItems(conForm);
}

void FloatingConView::createItems(ControllerForm *conForm)
{
    /* bezel */
    bezelItem = createBezelItem(NULL, conForm);
    scene()->addItem(bezelItem);

    if (conForm->isGeneralPurpose() == false) {
        /* HW keys */
        QList<HardwareKey *> &keyList = conForm->getKeyList();
        HardwareKey *hwKey = NULL;
        for (int i = 0; i < keyList.count(); i++) {
            hwKey = keyList.at(i);
            if (hwKey != NULL) {
                createKeyItem(bezelItem, conForm, hwKey);
            }
        }
    } else {
        GeneralPurposeCon *generalCon = new GeneralPurposeCon();

        generalCon->createHeaderBarAndBorder(scene(), parent->getMainWindow()->getUiInfo(), true);
        QList<HWKeyButton *> buttons
                    = generalCon->createButtons(scene(), parentWidget(), conForm);

        for (int i = 0; i < buttons.count(); i++) {
            HWKeyButton *button = buttons.at(i);
            if (button->getSlot() == NULL) {
                continue;
            }
            connect(button, SIGNAL(clicked()),
                    parent->getMainWindow()->getPopupMenu(), button->getSlot());
        }
    }
}

/* override */
void FloatingConView::grabWindow(QPoint pos)
{
    SkinView::grabWindow(pos);

    conPos = parent->pos();
}

/* override */
void FloatingConView::releaseWindow()
{
    SkinView::releaseWindow();

    conPos = SKINVIEW_NULLITY_POSITION;
}

/* override */
QRegion FloatingConView::getKeyWinRegion(
    QWidget *base, QRect &keyRect, LayoutForm::SkinImgType type)
{
    return ((MainWindow *)parent->parentWidget())->
        getUiInfo()->getConKeyRegion(base, keyRect, type);
}

/* override */
void FloatingConView::resizeEvent(QResizeEvent *event)
{
    /* do nothing */

    SkinView::resizeEvent(event);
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

/* override */
void FloatingConView::mousePressEvent(QMouseEvent *event)
{
    SkinView::mousePressEvent(event);

    if (bezelItem->isHWKeyHandling() == true) {
        /* do nothing */
        return;
    }

    if (event->button() == Qt::LeftButton) {
        grabWindow(event->globalPos());
    }
}

/* override */
void FloatingConView::mouseReleaseEvent(QMouseEvent *event)
{
    SkinView::mouseReleaseEvent(event);

    if (bezelItem->isHWKeyHandling() == true) {
        /* do nothing */
        return;
    }

    if (event->button() == Qt::LeftButton) {
        if (rubberBand != NULL) {
            rubberBand->hide();
        }
    }

    releaseWindow();

    MainWindow *win = ((MainWindow *)parent->parentWidget());

    int dockPos = isDockable((QWidget *)win, (QWidget *)parent);
    if (dockPos != -1) {
        /* toggle */
        win->openController(
            win->getUiState()->getConState()->getConFormIndex(), dockPos);
        return;
    }
}

/* override */
void FloatingConView::mouseMoveEvent(QMouseEvent *event)
{
    SkinView::mouseMoveEvent(event);

    if (bezelItem->isHWKeyHandling() == true) {
        /* do nothing */
        return;
    }

    if (isGrabWindow() == true) {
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

FloatingConView::~FloatingConView()
{
    qDebug("destroy floating controller view");

    if (rubberBand != NULL) {
        rubberBand->close();
        delete rubberBand;
        rubberBand = NULL;
    }
}
