/*
 * Qt UI
 *
 * Copyright (C) 2017 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Jihye Kim <jihye424.kim@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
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

#include <QWidget>

#include "generalskinview.h"
#include "mainwindow.h"

GeneralSkinView::GeneralSkinView(QGraphicsScene *scene, QWidget *parent)
    : MainView(scene, parent)
{
}

GeneralSkinView::~GeneralSkinView()
{
    qDebug("destroy general skin view");
}

/* override */
void GeneralSkinView::resizeEvent(QResizeEvent *event)
{
    qDebug() << "resize general skin view:" << size();
    SkinView::resizeEvent(event);
}

/* override */
void GeneralSkinView::mousePressEvent(QMouseEvent *event)
{
    SkinView::mousePressEvent(event);

    if (event->button() == Qt::LeftButton) {
        grabWindow(event->globalPos());
    }
}

/* override */
void GeneralSkinView::mouseReleaseEvent(QMouseEvent *event)
{
    SkinView::mouseReleaseEvent(event);

    if (event->button() == Qt::LeftButton) {
        releaseWindow();
    }
}

/* override */
void GeneralSkinView::mouseMoveEvent(QMouseEvent *event)
{
    SkinView::mouseMoveEvent(event);

    if (isGrabWindow() == true) {
        win->move(grabWinPos + (event->globalPos() - grabPos));
    }
}

void GeneralSkinView::createItems()
{
    qDebug() << "create items for general skin view";

    QSize size = win->getUiInfo()->getMainSize();

    // header bar
    scene()->addRect(0, 0, size.width(), HEADER_BAR_HEIGHT,
                    QPen(Qt::NoPen), QBrush(win->getUiInfo()->getVMColor()));
    // header
    QBrush brush(QColor(244, 244, 244));
    scene()->addRect(0, HEADER_BAR_HEIGHT, size.width(), HEADER_HEIGHT, QPen(Qt::NoPen), brush);

    if (BORDER_SIZE > 0) {
        float osize = OUT_LINE_SIZE / 2;
        float isize = INNER_LINE_SIZE / 2;
        float bsize = (BORDER_SIZE - INNER_LINE_SIZE - OUT_LINE_SIZE) / 2;

        // out line
        if (osize > 0) {
            QPen outPen(QColor(153, 153, 153), OUT_LINE_SIZE, Qt::SolidLine);
            // left
            scene()->addLine(osize, HEADER_BAR_HEIGHT + osize, osize, size.height(), outPen);
            // bottom
            scene()->addLine(osize, size.height() - osize, size.width() - osize, size.height() - osize, outPen);
            // right
            scene()->addLine(size.width() - osize, HEADER_BAR_HEIGHT + osize, size.width() - osize, size.height(), outPen);
        }

        // border line
        if (bsize > 0) {
            QPen borderPen(QColor(244, 244, 244), BORDER_SIZE - INNER_LINE_SIZE - OUT_LINE_SIZE, Qt::SolidLine);
            float offset = OUT_LINE_SIZE + bsize;
            // left
            scene()->addLine(offset, HEADER_HEIGHT + bsize, offset, size.height() - offset, borderPen);
            // bottom
            scene()->addLine(offset, size.height() - offset, size.width() - offset, size.height() - offset, borderPen);
            // right
            scene()->addLine(size.width() - offset, HEADER_HEIGHT + bsize, size.width() - offset, size.height() - offset, borderPen);
        }
        // inner line
        if (isize > 0) {
            QPen innerPen(QColor(153, 153, 153), INNER_LINE_SIZE, Qt::SolidLine);
            // top
            scene()->addLine(BORDER_SIZE - isize, HEADER_HEIGHT - isize,
                    size.width() - BORDER_SIZE + isize, HEADER_HEIGHT - isize, innerPen);
            // left
            scene()->addLine(BORDER_SIZE - isize, HEADER_HEIGHT - isize,
                    BORDER_SIZE - isize, size.height() - BORDER_SIZE + isize, innerPen);
            // bottom
            scene()->addLine(BORDER_SIZE - isize, size.height() - BORDER_SIZE + isize,
                    size.width() - BORDER_SIZE, size.height() - BORDER_SIZE + isize, innerPen);
            // right
            scene()->addLine(size.width() - BORDER_SIZE + isize, HEADER_HEIGHT - isize,
                    size.width() - BORDER_SIZE + isize, size.height() - BORDER_SIZE + isize, innerPen);
        }
    }

    QGraphicsTextItem *title = new QGraphicsTextItem(win->getUiInfo()->getVmName());
    title->setDefaultTextColor(QColor(88, 88, 88));
    scene()->addItem(title);
    QRectF rect = title->boundingRect();
    int y = (HEADER_HEIGHT - HEADER_BAR_HEIGHT - rect.height()) / 2;
    title->setPos(BORDER_SIZE + 5, HEADER_BAR_HEIGHT + y);
}

QSize GeneralSkinView::getMainSize()
{
    QSize size = win->getUiInfo()->getMainForm()->
            skinImg[LayoutForm::normal].size() * win->getUiInfo()->getUiState()->getScaleFactor();

    size.setWidth(size.width() + BORDER_SIZE * 2);
    size.setHeight(size.height() + HEADER_HEIGHT + BORDER_SIZE);

    return size;
}

QRegion GeneralSkinView::getMainRegion()
{
    QImage *mainImage = &(win->getUiInfo()->getMainForm()->skinImg[LayoutForm::normal]);
    QImage regionImage = mainImage->scaled(
            mainImage->width() * win->getUiInfo()->getUiState()->getScaleFactor() + BORDER_SIZE * 2,
            mainImage->height() * win->getUiInfo()->getUiState()->getScaleFactor()
                                + HEADER_HEIGHT + BORDER_SIZE).createAlphaMask();

    return QRegion(QBitmap::fromImage(regionImage));
}
