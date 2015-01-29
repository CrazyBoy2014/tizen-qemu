/*
 * Qt UI
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * GiWoong Kim <giwoong.kim@samsung.com>
 * SeokYeon Hwang <syeon.hwang@samsung.com>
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

#include <QApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlProperty>

#include "qt5_supplement.h"
#include "mainwindow.h"
#include "uiinformation.h"
#include "hardwarekey.h"
#include "floatingcontroller.h"
#include "xmllayoutparser.h"
#include "ui/xml/emulatoruitype.h"
#include "uiutil.h"

extern "C" {
#include "emul_state.h"
}

//using namespace std;
void qMessageOutput(QtMsgType, const QMessageLogContext &, const QString &);
void loadMainFormFromQML(QFile *, UIInformation *);
void loadConFormFromQML(QFile *, UIInformation *);
void loadMainFormFromXML(QFile *, UIInformation *);
void loadConFormFromXML(QFile *, UIInformation *);

QApplication *qt5App = NULL;

static int argc = 0;
static char *argv[0];

static void *captureRequestListener;
static void (*captureRequestHandler)(void *);

static MainWindow *mainwindow;
static UIInformation *uiInfo;

#define SKIN_PROPERTIES_FILE_NAME ".skin.properties"
#define SKIN_PROPERTY_WINDOW_X "window.x"
#define SKIN_PROPERTY_WINDOW_Y "window.y"
#define SKIN_PROPERTY_WINDOW_SCALE "window.scale"
#define SKIN_PROPERTY_WINDOW_TOPMOST "window.ontop"
#define SKIN_PROPERTY_CONTROLLER_INDEX "controller.index"
#define SKIN_PROPERTY_CONTROLLER_DOCK "controller.dock"

#define SKIN_INFO_FILE_NAME "info.ini"
#define FORM_FILE_NAME "layout.xml"
#define CON_FORM_SUBPATH "controller"

class ConFile {
public:
    QFile *formFile;
    int priority;
};

void qt5_gui_init(void)
{
    QCoreApplication::setApplicationName("Tizen Emulator");

    qDebug() << "* Qt version :" << QT_VERSION_STR;
    qDebug() << "* working path :" << QDir::currentPath();
    qDebug() << "* binary path :" << QCoreApplication::applicationDirPath();

    uiInfo = new UIInformation();

    /* parameter parsing */
    // TODO:

    uiInfo->vmName = QString(get_emul_vm_name()).trimmed();
    uiInfo->resolution.setWidth(get_emul_resolution_width());
    uiInfo->resolution.setHeight(get_emul_resolution_height());
    uiInfo->basePort = get_emul_vm_base_port();

    uiInfo->vmDataPath = get_emul_vm_data_path();
    if (uiInfo->vmDataPath.endsWith(QDir::separator()) == false) {
        uiInfo->vmDataPath += QDir::separator();
    }

    uiInfo->skinPath = QDir(get_emul_skin_path()).canonicalPath();
    if (uiInfo->skinPath.endsWith(QDir::separator()) == false) {
        uiInfo->skinPath += QDir::separator();
    }

    /* read skin information */
    QSettings skinInfo(uiInfo->skinPath + SKIN_INFO_FILE_NAME,
        QSettings::IniFormat);
    QString skinName = skinInfo.value("skin.name").toString();
    if (skinName.isEmpty() == true) {
        skinName = "Undefined";
    }
    uiInfo->skinName = skinName;

    /* read MRU information */
    QSettings mruInfo(uiInfo->vmDataPath + SKIN_PROPERTIES_FILE_NAME,
        QSettings::IniFormat);
    int scale = mruInfo.value(SKIN_PROPERTY_WINDOW_SCALE).toInt();
    qDebug("previous scale value is %d", scale);

    if (scale <= 0) {
        scale = 50; /* default scale */
    }
    uiInfo->uiState.mainFormScale = scale;

    /* XML */
    // TODO: convert QML to XML

    /* Register custom QML elements */
    qmlRegisterType<RegionType>("EmulatorComponent", 1, 0, "Region");
    qmlRegisterType<HardwareKeyType>("EmulatorComponent", 1, 0, "Key");
    qmlRegisterType<KeyListType>("EmulatorComponent", 1, 0, "KeyList");

    /* load main form */
    QFile mainXMLFile(uiInfo->skinPath + FORM_FILE_NAME);
    loadMainFormFromXML(&mainXMLFile, uiInfo);

    /* load controller forms */
    QDir skinDir(uiInfo->skinPath + CON_FORM_SUBPATH);
    QFileInfoList entries = skinDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);

    if (entries.isEmpty() == false) {
        /* sort by priority */
        QList<ConFile *> conFileList;

        for (int i = 0; i < entries.size(); i++) {
            ConFile *conFile = new ConFile();

            QString conPath = entries.at(i).filePath() + QDir::separator();
            conFile->formFile = new QFile(conPath + FORM_FILE_NAME);
            QSettings conInfo(conPath + SKIN_INFO_FILE_NAME, QSettings::IniFormat);
            conFile->priority = conInfo.value("priority").toInt();

            int j = 0;
            for ( ; j < conFileList.size(); j++) {
                if (conFileList.at(j)->priority > conFile->priority) {
                    break;
                }
            }
            conFileList.insert(j, conFile);
        }

        /* loading */
        for (int i = 0; i < conFileList.size(); i++) {
            loadConFormFromXML(conFileList.at(i)->formFile, uiInfo);
            delete conFileList.at(i)->formFile;
            delete conFileList.at(i);
        }
    }

    /* GUI */
    qDebug("start!");

    mainwindow = new MainWindow(uiInfo);
    mainwindow->setCaptureRequestHandler(captureRequestListener, captureRequestHandler);

    /* position */
    QRect hostBounds = UIUtil::getHostScreenBounds();
    qDebug() << "host geometry : " << hostBounds;

    int defaultValueX = hostBounds.x() - 1;
    int defaultValueY = hostBounds.y() - 1;
    int xx = mruInfo.value(SKIN_PROPERTY_WINDOW_X, defaultValueX).toInt();
    int yy = mruInfo.value(SKIN_PROPERTY_WINDOW_Y, defaultValueY).toInt();

    if (xx == defaultValueX || yy == defaultValueY) {
        xx = yy = 80 + (uiInfo->basePort % 100); /* default position */
    } else {
        qDebug("previous position value : (%d, %d)", xx, yy);

        xx = qMax(xx, hostBounds.x());
        xx = qMin(xx, hostBounds.x() + hostBounds.width() - 100);
        yy = qMax(yy, hostBounds.y());
        yy = qMin(yy, hostBounds.y() + hostBounds.height() - 100);
    }

    mainwindow->move(xx, yy);
    qDebug("current position value : (%d, %d)", xx, yy);

    bool onTop = mruInfo.value(SKIN_PROPERTY_WINDOW_TOPMOST).toBool();
    if (onTop == true) {
        mainwindow->setTopMost(true);
    }

    mainwindow->show();

    /* controller */
    const int defaultDockPos = Qt::AlignRight | Qt::AlignCenter;
    mainwindow->getUIState()->conState.recentlyDockPos = defaultDockPos;

    int conIndex = mruInfo.value(SKIN_PROPERTY_CONTROLLER_INDEX).toInt();
    if (conIndex >= 0 && conIndex < uiInfo->conFormList.count()) {
        int conDockPos = mruInfo.value(SKIN_PROPERTY_CONTROLLER_DOCK).toInt();
        if (conDockPos <= 0) {
            conDockPos = defaultDockPos;
        }

        mainwindow->openController(conIndex, conDockPos);
    }

    mainwindow->startSwapper();
}

void qt5_destroy()
{
    qDebug("qt5 destroy");

    /* write MRU information */
    QSettings mruInfo(uiInfo->vmDataPath + SKIN_PROPERTIES_FILE_NAME,
        QSettings::IniFormat);
    mruInfo.setValue(SKIN_PROPERTY_WINDOW_X, mainwindow->pos().x());
    mruInfo.setValue(SKIN_PROPERTY_WINDOW_Y, mainwindow->pos().y());
    mruInfo.setValue(SKIN_PROPERTY_WINDOW_SCALE, uiInfo->uiState.mainFormScale);
    mruInfo.setValue(SKIN_PROPERTY_WINDOW_TOPMOST, uiInfo->uiState.isOnTop());
    mruInfo.setValue(SKIN_PROPERTY_CONTROLLER_INDEX, uiInfo->uiState.conState.conFormIndex);

    DockingController *con = uiInfo->uiState.conState.dockingCon;
    if (con != NULL) {
        mruInfo.setValue(SKIN_PROPERTY_CONTROLLER_DOCK, con->getDockPos());
    } else {
        mruInfo.setValue(SKIN_PROPERTY_CONTROLLER_DOCK, 0);
    }

    /* clean up */
    mainwindow->terminateSwapper();

    mainwindow->closeController();

    /* TODO : destroy mainwindow and qt5App */

    delete uiInfo;
}

void qt5_early_prepare(void)
{
    Q_INIT_RESOURCE(resource);
    qInstallMessageHandler(qMessageOutput);

#ifdef CONFIG_DARWIN
#define LIBQCOCOA "libqcocoa.dylib"
    /* load libqcocoa.dylib */
    QStringList libPaths = QCoreApplication::libraryPaths();
    qDebug() << "default Qt plugin library path : " << libPaths;

    int i = 0;
    for ( ; i < libPaths.count(); i++) {
        QFileInfo libFileInfo(libPaths.at(i) + QDir::separator() +
            "platforms" + QDir::separator() + LIBQCOCOA);
        if (libFileInfo.exists() == true) {
            break;
        }
    }

    if (i >= libPaths.count()) {
        qDebug() << LIBQCOCOA << " file not found. " <<
            "Qt plugin library path is converted to current path.";
        QCoreApplication::setLibraryPaths(QStringList(QDir::currentPath()));
    }
#endif

    qt5App = new QApplication(argc, argv);
}

void qt5_prepare(void)
{
    qt5_gui_init();
}

void qt5_update_internal(void *data, int width, int height)
{
    QPixmap pixmap = QPixmap();
    QLabel *screenWidget = mainwindow->getScreenWidget();

    /*
     * TODO: support rotation.
     */

    QImage image = QImage((uchar *)data, width, height, QImage::Format_RGB32);
    pixmap.convertFromImage(image);
    screenWidget->setPixmap(pixmap.scaled(screenWidget->size(),
        Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void qt5_switch_internal(void)
{
}

void qt5_refresh_internal(void)
{
    qt5App->processEvents();
}

void qt5_register_capture_request_listener(void *listener, void (*handler)(void *))
{
    if (mainwindow) {
        mainwindow->setCaptureRequestHandler(listener, handler);
    }

    captureRequestListener = listener;
    captureRequestHandler = handler;
}

void qt5_unregister_capture_request_listener(void *listener)
{
    if (mainwindow) {
        mainwindow->unsetCaptureRequestHandler(listener);
    }

    captureRequestListener = NULL;
    captureRequestHandler = NULL;
}

void qt5_process_captured(bool captured, void *pixels, int width, int height)
{
    if (mainwindow) {
        mainwindow->processCaptured(captured, pixels, width, height);
    }
}

void qMessageOutput(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    QByteArray localMsg = msg.toLocal8Bit();
    QByteArray dateMsg = QDateTime::currentDateTime().toString("hh:mm:ss").toLocal8Bit();

    switch (type) {
    case QtDebugMsg:
        fprintf(stdout, "%s [Debug:%s:%u] %s\n", dateMsg.constData(),
            context.category, context.line, localMsg.trimmed().constData());
        break;
    case QtWarningMsg:
        fprintf(stdout, "%s [Warning:%s:%u] %s\n", dateMsg.constData(),
            context.category, context.line, localMsg.trimmed().constData());
        break;
    case QtCriticalMsg:
        fprintf(stderr, "%s [Critical:%s:%u] %s\n", dateMsg.constData(),
            context.category, context.line, localMsg.trimmed().constData());
        break;
    case QtFatalMsg:
        fprintf(stderr, "%s [Fatal:%s:%u] %s\n", dateMsg.constData(),
            context.category, context.line, localMsg.trimmed().constData());

        QString err;
        QMessageBox::critical(0, "Emulator",
                              QString("An internal error occurred.\n: ") +
                              err.sprintf("%s", (localMsg.trimmed()).constData()) +
                              "\n\nEmulator will now exit.");
        abort();
    }
}

void loadMainFormFromQML(QFile *file, UIInformation *uiInfo/* out */)
{
    if (file->exists() == false) {
        qFatal("%s is not found", qPrintable(file->fileName()));
    }

    qDebug("main form is loaded from %s", qPrintable(file->fileName()));

    qmlRegisterType<EmulatorUIType>("EmulatorComponent", 1, 0, "EmulatorUI");
    qmlRegisterType<FormListType>("EmulatorComponent", 1, 0, "FormList");
    qmlRegisterType<FormType>("EmulatorComponent", 1, 0, "Form");

    /* QML */
    QQmlEngine *engine = new QQmlEngine();
    QQmlComponent *component = new QQmlComponent(engine);

    component->loadUrl(QUrl::fromLocalFile(file->fileName()));
    if (!component->isReady()) {
        qWarning("%s", qPrintable(component->errorString()));
    }

    QObject *object = component->create();
    if (object != NULL) {
        QFileInfo fileInfo(*file);
        qDebug() << "xml version :" << QQmlProperty::read(object, "version").toString();

        EmulatorUIType *uiType = (EmulatorUIType *)object;
        FormType *formType = NULL;
        KeyListType *keyListType = NULL;
        HardwareKeyType *hwKeyType = NULL;

        FormListType *formListType = uiType->formListType();
        for (int index = 0; index < formListType->getFormList()->count(); index++) {
            MainForm *mainForm = new MainForm(); /* dst */

            formType = (FormType *)formListType->getFormList()->at(index); /* src */

            mainForm->displayRegion = formType->getDisplayRegion();
            mainForm->skinImg[MainForm::normal].load(fileInfo.absolutePath()
                + QDir::separator() + formType->mainImageName());
            mainForm->skinImg[MainForm::pressed].load(fileInfo.absolutePath()
                + QDir::separator() + formType->pressedImageName());

            keyListType = formType->keyListType();
            if (keyListType != NULL) {
                for (int i = 0; i < keyListType->getKeyList()->count(); i++) {
                    hwKeyType = keyListType->getKeyList()->at(i);
                    if (hwKeyType != NULL) {
                        mainForm->keyList.append(new HardwareKey(hwKeyType->objectName(),
                            hwKeyType->keycode(), hwKeyType->region(), hwKeyType->tooltip()));
                    }
                }
            }

            uiInfo->mainFormList.append(mainForm);
        }

        delete object;
    }

    delete component;
    delete engine;
}

void loadConFormFromQML(QFile *file, UIInformation *uiInfo/* out */)
{
    if (file->exists() == false) {
        qWarning("%s is not found", qPrintable(file->fileName()));
        return;
    }

    qDebug("controller form is loaded from %s", qPrintable(file->fileName()));

    /* QML */
    QQmlEngine *engine = new QQmlEngine();
    QQmlComponent *component = new QQmlComponent(engine);

    component->loadUrl(QUrl::fromLocalFile(file->fileName()));
    if (!component->isReady()) {
        qWarning("%s", qPrintable(component->errorString()));
    }

    QObject *object = component->create();
    if (object != NULL) {
        QFileInfo fileInfo(*file);
        qDebug() << "xml version :" << QQmlProperty::read(object, "version").toString();

        FormType *formType = (FormType *)object;
        KeyListType *keyListType = NULL;
        HardwareKeyType *hwKeyType = NULL;

        QString conName = QQmlProperty::read(object, "name").toString();
        ControllerForm *conForm = new ControllerForm(
            conName.isEmpty() ? fileInfo.dir().dirName() : conName);

        conForm->conImg[ControllerForm::normal].load(fileInfo.absolutePath()
            + QDir::separator() + formType->mainImageName());
        conForm->conImg[ControllerForm::pressed].load(fileInfo.absolutePath()
            + QDir::separator() + formType->pressedImageName());

        keyListType = formType->keyListType();
        if (keyListType != NULL) {
            for (int i = 0; i < keyListType->getKeyList()->count(); i++) {
                hwKeyType = keyListType->getKeyList()->at(i);
                if (hwKeyType != NULL) {
                    conForm->keyList.append(new HardwareKey(hwKeyType->objectName(),
                        hwKeyType->keycode(), hwKeyType->region(), hwKeyType->tooltip()));
                }
            }
        }

        uiInfo->conFormList.append(conForm);

        delete object;
    }

    delete component;
    delete engine;
}

void loadMainFormFromXML(QFile *file, UIInformation *uiInfo/* out */)
{
    if (file->exists() == false) {
        qFatal("%s is not found", qPrintable(file->fileName()));
        return;
    }

    if (!file->open(QIODevice::ReadOnly | QIODevice::Text)) {
        qFatal("Couldn't open %s file", qPrintable(file->fileName()));
        return;
    }

    qDebug("main form is loaded from %s", qPrintable(file->fileName()));

    /* read xml */
    QFileInfo fileInfo(*file);
    QXmlStreamReader xml(file);

    XmlLayoutParser parser;

    MainForm *form = NULL;
    QXmlStreamReader::TokenType token;
    while (xml.atEnd() == false && xml.hasError() == false) {
        token = xml.readNext();
        /* If token is just StartDocument, go to next.*/
        if(token == QXmlStreamReader::StartDocument) {
            continue;
        }

        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == "EmulatorUI") {
                continue;
            }

            if (xml.name() == "version") {
                qDebug() << "xml version :" << xml.readElementText();
                continue;
            } else if (xml.name() == "form") { // TODO: formList
                form = parser.parseMainForm(xml, fileInfo.absolutePath());
                if (form != NULL) {
                    uiInfo->mainFormList.append(form);
                }
            }
        }
    }

    const bool hasError = xml.hasError();
    xml.clear();
    file->close();

    if (hasError == true) {
        qFatal("Invalid xml format");
        return;
    }
}

void loadConFormFromXML(QFile *file, UIInformation *uiInfo/* out */)
{
    if (file->exists() == false) {
        qWarning("%s is not found", qPrintable(file->fileName()));
        return;
    }

    if (!file->open(QIODevice::ReadOnly | QIODevice::Text)) {
        qFatal("Couldn't open %s file", qPrintable(file->fileName()));
        return;
    }

    qDebug("controller form is loaded from %s", qPrintable(file->fileName()));

    /* read xml */
    QFileInfo fileInfo(*file);
    QXmlStreamReader xml(file);

    XmlLayoutParser parser;

    ControllerForm *form = NULL;
    QXmlStreamReader::TokenType token;
    while (xml.atEnd() == false && xml.hasError() == false) {
        token = xml.readNext();
        /* If token is just StartDocument, go to next.*/
        if(token == QXmlStreamReader::StartDocument) {
            continue;
        }

        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == "ControllerUI") {
                continue;
            }

            if (xml.name() == "version") {
                qDebug() << "xml version :" << xml.readElementText();
                continue;
            } else if (xml.name() == "form") {
                form = parser.parseControllerForm(xml, fileInfo.absolutePath());
                if (form != NULL) {
                    uiInfo->conFormList.append(form);
                }
            }
        }
    }

    const bool hasError = xml.hasError();
    xml.clear();
    file->close();

    if (hasError == true) {
        qFatal("Invalid xml format");
        return;
    }
}

#if 0
#define CONTROL_PRIORITY_MAX 10

int getControlIndex()
{
    int controlIndex = 0;
    int controlPriority = 0;
    int priority = CONTROL_PRIORITY_MAX;

    if (!uiInfo) {
        return controlIndex;
    }

    /* find high priority*/
    QString line;
    QDir skinDir(uiInfo->skinPath + CON_FORM_SUBPATH);
    QFileInfoList entries = skinDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (int i = 0; i < entries.size(); i++) {
        QFile iniFile(entries.at(i).filePath() + QDir::separator() + "info.ini");
        if (iniFile.exists()) {
            controlPriority = getPriority(&iniFile);
            if (controlPriority < priority) {
                controlIndex = i;
                priority = controlPriority;
            }
        }
    }

    return controlIndex;
}

int getPriority(QFile *file)
{
    int priority = CONTROL_PRIORITY_MAX;
    QRegExp rx("=");

    /* read priority in info.ini file */
    if (file->open(QFile::ReadOnly)) {
        QTextStream in(file);
        do {
            QString line = in.readLine();
            QStringList list = line.split(rx, QString::SkipEmptyParts);
            if (QString::compare(list.at(0), "priority",  Qt::CaseInsensitive) == 0) {
                priority = list.at(1).toInt();
            }
        } while(!in.atEnd());
        file->close();
    }

    return priority;
}
#endif
