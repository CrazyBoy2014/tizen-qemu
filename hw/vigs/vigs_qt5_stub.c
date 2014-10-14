#include "emulator_common.h"
#include "vigs_qt5.h"

uint32_t qt5_window_width = 0;
uint32_t qt5_window_height = 0;
int qt5_window_angle = 0;

bool vigs_qt5_enabled(void)
{
    return false;
}

void *vigs_qt5_display(void)
{
    return NULL;
}

void *vigs_qt5_gl_context_create(bool is_gl2)
{
    return NULL;
}
