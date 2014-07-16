#include <QApplication>
#include "qt5_internal.h"

//using namespace std;

static QApplication *app;

QT5Console::QT5Console()
{
    label = new QLabel();
    label->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    label->setAlignment(Qt::AlignCenter);
    label->setFixedSize(720 / 2, 1280 / 2);

    layout = new QVBoxLayout();
    layout->addWidget(label);
    layout->setContentsMargins( 0, 0, 0, 0);
    setLayout(layout);

    setWindowTitle(tr("Emulator with QT"));
}

QLabel *QT5Console::getLabel()
{
    return label;
}

int argc = 0;
char *argv[0];
static QT5Console *console;

void qt5_prepare(void)
{
    app = new QApplication(argc, argv);
    console = new QT5Console();
    console->show();
}

int qt5_get_win_id(void)
{
    return console->winId();
}

void qt5_update_internal(void *data, int width, int height)
{
    QPixmap pixmap = QPixmap();
    QLabel *label = console->getLabel();

    QImage image = QImage((uchar *)data, width, height, QImage::Format_ARGB32);
    pixmap.convertFromImage(image);

    label->setPixmap(pixmap.scaled(label->size(), Qt::KeepAspectRatio,
                Qt::SmoothTransformation));
}

void qt5_switch_internal(void)
{
}

void qt5_refresh_internal(void)
{
    app->processEvents();
}

void qt5_mouse_warp(void)
{
}

void sdl_mouse_define(void)
{
}
