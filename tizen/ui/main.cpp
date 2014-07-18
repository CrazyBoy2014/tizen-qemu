#include <QApplication>
#include <QtWidgets>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlProperty>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>

#include "mainwindow.h"
#include "uiinformation.h"
#include "hardwarekey.h"
#include "xml/hardwarekeytype.h"
#include "xml/keylisttype.h"
#include "xml/layouttype.h"


void loadSkinLayoutFromXML(QFile *, UIInformation *);
void loadControllerLayoutFromXML(QFile *, UIInformation *);

int main(int argc, char *argv[])
{
    Q_INIT_RESOURCE(resource);

    QApplication app(argc, argv);

    UIInformation uiInfo;

    /* parameter parsing */
    // TODO:
    QString vmName = "test";
    int basePort = 26100;

    uiInfo.vmName = vmName;
    uiInfo.basePort = basePort;

#if 0
    /* wearable */
    uiInfo.resolution.setWidth(320);
    uiInfo.resolution.setHeight(320);
    uiInfo.skinPath = "/skins/wearable-320x320-1btn/";
#elif 0
    /* mobile */
    uiInfo.resolution.setWidth(720);
    uiInfo.resolution.setHeight(1280);
    uiInfo.skinPath = "/skins/mobile-720x1280-3btn/";

    uiInfo.uiState.layoutScale = 50;
#else
    /* tv */
    uiInfo.resolution.setWidth(1920);
    uiInfo.resolution.setHeight(1080);
    uiInfo.skinPath = "/skins/tv-0.1/";

    uiInfo.uiState.layoutScale = 50;
#endif

    /* XML */
    // TODO: convert QML to XML

    // Register custom QML element
    qmlRegisterType<RegionType>("EmulatorComponent", 1, 0, "Region");
    qmlRegisterType<HardwareKeyType>("EmulatorComponent", 1, 0, "Key");
    qmlRegisterType<KeyListType>("EmulatorComponent", 1, 0, "KeyList");

    QFile skinXMLFile(":" + uiInfo.skinPath + "layout.qml");
    loadSkinLayoutFromXML(&skinXMLFile, &uiInfo);

    QFile conXMLFile(":" + uiInfo.skinPath + "controller-layout/Basic/layout.qml");
    loadControllerLayoutFromXML(&conXMLFile, &uiInfo);

    /* GUI */
    qDebug("start!");
    MainWindow window(&uiInfo);
    window.move(100, 100); // TODO: MRU
    window.show();

    return app.exec();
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
        layout->conImg[ControllerLayout::pressed].load(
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

        uiInfo->controllerList.append(layout);

        delete object;
    }

    delete component;
    delete engine;
}
