#ifndef __QT5_H__
#define __QT5_H__

#ifdef __cplusplus
#include <QtWidgets>

class QT5Console : public QWidget
{
    Q_OBJECT

public:
    QT5Console();
    QLabel *getLabel();

protected:

private:
    QLabel *label;
    QLayout *layout;
};
#endif

#ifdef __cplusplus
extern "C" {
#endif
void qt5_prepare(void);
int qt5_get_win_id(void);

void qt5_update_internal(void *data, int width, int height);
void qt5_switch_internal(void);
void qt5_refresh_internal(void);
void qt5_mouse_warp_internal(void);
void sdl_mouse_define_internal(void);
#ifdef __cplusplus
}
#endif

#endif // __QT5_H__
