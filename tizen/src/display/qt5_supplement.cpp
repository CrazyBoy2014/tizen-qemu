/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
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

#include <QApplication>
#include "qt5_supplement.h"

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlProperty>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>

#include "mainwindow.h"
#include "uiinformation.h"
#include "hardwarekey.h"
#include "ui/xml/hardwarekeytype.h"
#include "ui/xml/keylisttype.h"
#include "ui/xml/layouttype.h"

//using namespace std;
void qMessageOutput(QtMsgType, const QMessageLogContext &, const QString &);
void loadSkinLayoutFromXML(QFile *, UIInformation *);
void loadControllerLayoutFromXML(QFile *, UIInformation *);

static QApplication *app;

QT5Console::QT5Console()
{

}

static int argc = 0;
static char *argv[0];
//static QT5Console *console;
static MainWindow *mainwindow;
static UIInformation *uiInfo;

void qt5_skin_init(void)
{
    Q_INIT_RESOURCE(resource);
    qInstallMessageHandler(qMessageOutput);

//    QApplication app(argc, argv);

    app = new QApplication(argc, argv);
    uiInfo = new UIInformation();

    /* parameter parsing */
    // TODO:
    QString vmName = "test";
    int basePort = 26100;

    uiInfo->vmName = vmName;
    uiInfo->basePort = basePort;

#if 0
    /* wearable */
    uiInfo->resolution.setWidth(320);
    uiInfo->resolution.setHeight(320);
    uiInfo->skinPath = "/skins/wearable-320x320-1btn/";
#elif 1
    /* mobile */
    uiInfo->resolution.setWidth(720);
    uiInfo->resolution.setHeight(1280);
    uiInfo->skinPath = "/skins/mobile-720x1280-3btn/";

    uiInfo->uiState.layoutScale = 50;
#endif

    /* XML */
    // TODO: convert QML to XML

    // Register custom QML element
    qmlRegisterType<RegionType>("EmulatorComponent", 1, 0, "Region");
    qmlRegisterType<HardwareKeyType>("EmulatorComponent", 1, 0, "Key");
    qmlRegisterType<KeyListType>("EmulatorComponent", 1, 0, "KeyList");

    QFile skinXMLFile(":" + uiInfo->skinPath + "layout.qml");
    loadSkinLayoutFromXML(&skinXMLFile, uiInfo);

    QFile conXMLFile(":" + uiInfo->skinPath + "controller-layout/Basic/layout.qml");
    loadControllerLayoutFromXML(&conXMLFile, uiInfo);

    /* GUI */
    qDebug("start!");
    mainwindow = new MainWindow(uiInfo);
//    mainwindow->move(100, 100); // TODO: MRU
    mainwindow->show();

//    app.exec();
}

void qt5_early_prepare(void)
{
    Q_INIT_RESOURCE(resource);

    app = new QApplication(argc, argv);
}

void qt5_prepare(void)
{
    qt5_skin_init();

//    app = new QApplication(argc, argv);
//    console = new QT5Console();
//    console->show();
}

void qt5_update_internal(void *data, int width, int height)
{
    QPixmap pixmap = QPixmap();
    QLabel *label = mainwindow->getLabel();

    QImage image = QImage((uchar *)data, width, height, QImage::Format_ARGB32);
    pixmap.convertFromImage(image);
    label->setPixmap(pixmap.scaled(label->size(), Qt::KeepAspectRatio,
                Qt::SmoothTransformation));
    label->show();
}

void qt5_switch_internal(void)
{
}

void qt5_pre_refresh_internal(void)
{
    mainwindow->makeCurrent(true);
}

void qt5_post_refresh_internal(void)
{
    mainwindow->makeCurrent(false);
    app->processEvents();
}

void qMessageOutput(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    QByteArray localMsg = msg.toLocal8Bit();
    QByteArray dateMsg = QDateTime::currentDateTime().toString("hh:mm:ss").toLocal8Bit();

    switch (type) {
    case QtDebugMsg:
        fprintf(stdout, "%s [Debug:%s:%u] %s\n", dateMsg.constData(),
            context.category, context.line, localMsg.constData());
        break;
    case QtWarningMsg:
        fprintf(stdout, "%s [Warning:%s:%u] %s\n", dateMsg.constData(),
            context.category, context.line, localMsg.constData());
        break;
    case QtCriticalMsg:
        fprintf(stderr, "%s [Critical:%s:%u] %s\n", dateMsg.constData(),
            context.category, context.line, localMsg.constData());
        break;
    case QtFatalMsg:
        fprintf(stderr, "%s [Fatal:%s:%u] %s\n", dateMsg.constData(),
            context.category, context.line, localMsg.constData());
        abort();
    }
}

void loadSkinLayoutFromXML(QFile *file, UIInformation *uiInfo/* out */)
{
    if (file->exists() == false) {
        qDebug("skin xml file is null");
        return;
    }

    qDebug("load skin layout from %s", file->fileName().toLocal8Bit().data());

    qmlRegisterType<LayoutType>("EmulatorComponent", 1, 0, "Layout");

    /* QML */
    QQmlEngine *engine = new QQmlEngine();
    QQmlComponent *component = new QQmlComponent(engine);

    QUrl qmlSource("qrc" + file->fileName());
    // Other possible QML files that are used engine->addImportPath("qrc:/other");
    component->loadUrl(qmlSource);
    if (!component->isReady()) {
        qWarning("%s", qPrintable(component->errorString()));
        //return -1;
    }
    QObject *object = component->create();

    if (object != NULL) {
        QFileInfo fileInfo(*file);
        qDebug() << "xml version :" << QQmlProperty::read(object, "version").toString();

        LayoutType *layoutType = NULL;
        KeyListType *keyListType = NULL;
        HardwareKeyType *hwKeyType = NULL;

        QObjectList layoutTypeList = object->children();
        for (int index = 0; index < layoutTypeList.count(); index++) {
            SkinLayout *layout = new SkinLayout(); /* dst */

            layoutType = (LayoutType *)layoutTypeList.at(index); /* src */

            layout->displayRegion = layoutType->displayRegion();
            layout->skinImg[SkinLayout::normal].load(
                        fileInfo.absolutePath() + "/" + layoutType->mainImageName());
            layout->skinImg[SkinLayout::pressed].load(
                        fileInfo.absolutePath() + "/" + layoutType->pressedImageName());

            keyListType = layoutType->keyListType();
            if (keyListType != NULL) {
                for (int i = 0; i < keyListType->list.count(); i++) {
                    hwKeyType = keyListType->list.at(i);
                    if (hwKeyType != NULL) {
                        layout->keyList.append(
                                    new HardwareKey(hwKeyType->objectName(), hwKeyType->keycode(),
                                                    hwKeyType->region(), hwKeyType->tooltip()));
                    }
                }
            }

            uiInfo->layoutList.append(layout);
        }

        delete object;
    }

    delete component;
    delete engine;
}

void loadControllerLayoutFromXML(QFile *file, UIInformation *uiInfo/* out */)
{
    if (file->exists() == false) {
        qDebug("con xml file is null");
        return;
    }

    qDebug("load con layout from %s", file->fileName().toLocal8Bit().data());

    /* QML */
    QQmlEngine *engine = new QQmlEngine();
    QQmlComponent *component = new QQmlComponent(engine);

    QUrl qmlSource("qrc" + file->fileName());
    component->loadUrl(qmlSource);
    if (!component->isReady()) {
        qWarning("%s", qPrintable(component->errorString()));
    }
    QObject *object = component->create();

    if (object != NULL) {
        QFileInfo fileInfo(*file);
        qDebug() << "xml version :" << QQmlProperty::read(object, "version").toString();

        LayoutType *layoutType = (LayoutType *)object;
        KeyListType *keyListType = NULL;
        HardwareKeyType *hwKeyType = NULL;

        ControllerLayout *layout = new ControllerLayout();
        layout->conImg[ControllerLayout::normal].load(
                    fileInfo.absolutePath() + "/" + layoutType->mainImageName());

        keyListType = layoutType->keyListType();
        if (keyListType != NULL) {
            for (int i = 0; i < keyListType->list.count(); i++) {
                hwKeyType = keyListType->list.at(i);
                if (hwKeyType != NULL) {
                    layout->keyList.append(
                                new HardwareKey(hwKeyType->objectName(), hwKeyType->keycode(),
                                                hwKeyType->region(), hwKeyType->tooltip()));
                }
            }
        }

        uiInfo->controllerList.append(layout);

        delete object;
    }

    delete component;
    delete engine;
}
