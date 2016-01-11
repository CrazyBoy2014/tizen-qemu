/*
 * Qt keyboard helper
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Sungmin Ha <sungmin82.ha@samsung.com>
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

#include <QtWidgets>

#include "keyboardhelper.h"
#include "mainwindow.h"

extern "C" {
#include "emul_state.h"
#include "util/ui_operations.h"

void virtio_keyboard_event(int keycode);
bool is_display_off(void);
}

KeyboardHelper::KeyboardHelper(QWidget *parent)
{
    this->parent = parent;
    this->mtTracker = NULL;
    this->numLockState = false;
    this->capsLockState = false;

    createKeyMap();
    createKeypadMap();
}

void KeyboardHelper::createKeypadMap()
{
    keypadMap.insert(48, Qt::Key_Insert);
    keypadMap.insert(49, Qt::Key_End);
    keypadMap.insert(50, Qt::Key_Down);
    keypadMap.insert(51, Qt::Key_PageDown);
    keypadMap.insert(52, Qt::Key_Left);
    keypadMap.insert(53, Qt::Key_Clear);
    keypadMap.insert(54, Qt::Key_Right);
    keypadMap.insert(55, Qt::Key_Home);
    keypadMap.insert(56, Qt::Key_Up);
    keypadMap.insert(57, Qt::Key_PageUp);
    keypadMap.insert(46, Qt::Key_Delete);
    keypadMap.insert(42, 106);  /* * */
    keypadMap.insert(45, 109);  /* - */

    keypadMap.insert(Qt::Key_Insert, 48);
    keypadMap.insert(Qt::Key_End, 49);
    keypadMap.insert(Qt::Key_Down, 50);
    keypadMap.insert(Qt::Key_PageDown, 51);
    keypadMap.insert(Qt::Key_Left, 52);
    keypadMap.insert(Qt::Key_Clear, 53);
    keypadMap.insert(Qt::Key_Right, 54);
    keypadMap.insert(Qt::Key_Home, 55);
    keypadMap.insert(Qt::Key_Up, 56);
    keypadMap.insert(Qt::Key_PageUp, 57);
    keypadMap.insert(Qt::Key_Delete, 46);
}

void KeyboardHelper::createKeyMap()
{
    /* characters */
    /* q ~ p */
    keyMap.insert(81, 16);
    keyMap.insert(87, 17);
    keyMap.insert(69, 18);
    keyMap.insert(82, 19);
    keyMap.insert(84, 20);
    keyMap.insert(89, 21);
    keyMap.insert(85, 22);
    keyMap.insert(73, 23);
    keyMap.insert(79, 24);
    keyMap.insert(80, 25);

    /* a ~ l */
    keyMap.insert(65, 30);
    keyMap.insert(83, 31);
    keyMap.insert(68, 32);
    keyMap.insert(70, 33);
    keyMap.insert(71, 34);
    keyMap.insert(72, 35);
    keyMap.insert(74, 36);
    keyMap.insert(75, 37);
    keyMap.insert(76, 38);

    /* z ~ m */
    keyMap.insert(90, 44);
    keyMap.insert(88, 45);
    keyMap.insert(67, 46);
    keyMap.insert(86, 47);
    keyMap.insert(66, 48);
    keyMap.insert(78, 49);
    keyMap.insert(77, 50);

    /* signs */
    keyMap.insert(32, 57); /* space */
    keyMap.insert(44, 51); /* , */
    keyMap.insert(46, 52); /* . */
    keyMap.insert(59, 39); /* ; */
    keyMap.insert(47, 53); /* / */
    keyMap.insert(42, 55); /* * */
    keyMap.insert(106, 55); /* * */
    keyMap.insert(45, 12); /* - */
    keyMap.insert(109, 74); /* - */
    keyMap.insert(61, 13); /* = */
    keyMap.insert(91, 26); /* [ */
    keyMap.insert(93, 27); /* ] */
    keyMap.insert(92, 43); /* \ */
    keyMap.insert(43, 78); /* + */
    keyMap.insert(39, 40); /* Single quote */
    keyMap.insert(96, 41); /* ` */

    /* special keys */
    keyMap.insert(Qt::Key_Return, 28); /* return */
    keyMap.insert(Qt::Key_Enter, 28); /* enter */
    keyMap.insert(Qt::Key_Escape, 1); /* escape */
    keyMap.insert(Qt::Key_Tab, 15); /* tab */
    keyMap.insert(Qt::Key_Backtab, 15); /* shift tab */
    keyMap.insert(Qt::Key_Backspace, 14); /* backspace */
    keyMap.insert(Qt::Key_Pause, 198); /* pause/break */
    keyMap.insert(Qt::Key_PageUp, 73); /* PgUp */
    keyMap.insert(Qt::Key_PageDown, 81); /* PgDn */
    keyMap.insert(Qt::Key_Home, 71); /* Home */
    keyMap.insert(Qt::Key_End, 79); /* End */
    keyMap.insert(Qt::Key_Insert, 82); /* Insert */
    keyMap.insert(Qt::Key_Delete, 83); /* delete */

    /* arrow keys */
    keyMap.insert(Qt::Key_Up, 72); /* up arrow */
    keyMap.insert(Qt::Key_Down, 80); /* down arrow */
    keyMap.insert(Qt::Key_Left, 75); /* left arrow */
    keyMap.insert(Qt::Key_Right, 77); /* right arrow */

    /* modifiers */
    keyMap.insert(Qt::Key_Shift, 42); /* shift */
#ifdef CONFIG_DARWIN
    keyMap.insert(Qt::Key_Meta, 29); /* ctrl for Mac */
#else
    keyMap.insert(Qt::Key_Control, 29); /* ctrl */
#endif
    keyMap.insert(Qt::Key_Alt, 56); /* alt */

    /* numbers */
    keyMap.insert(48, 11); /* 0 */
    keyMap.insert(49, 2);  /* 1 */
    keyMap.insert(50, 3);  /* 2 */
    keyMap.insert(51, 4);  /* 3 */
    keyMap.insert(52, 5);  /* 4 */
    keyMap.insert(53, 6);  /* 5 */
    keyMap.insert(54, 7);  /* 6 */
    keyMap.insert(55, 8);  /* 7 */
    keyMap.insert(56, 9);  /* 8 */
    keyMap.insert(57, 10); /* 9 */

    /* shift + numbers */
    keyMap.insert(126, 41); /* ~ */
    keyMap.insert(33, 2); /* ! */
    keyMap.insert(64, 3); /* @ */
    keyMap.insert(35, 4); /* # */
    keyMap.insert(36, 5); /* $ */
    keyMap.insert(37, 6); /* % */
    keyMap.insert(94, 7); /* ^ */
    keyMap.insert(38, 8); /* & */
    keyMap.insert(40, 10); /* ( */
    keyMap.insert(41, 11); /* ) */

    /* shift + signs */
    keyMap.insert(95, 12); /* _ */
    keyMap.insert(124, 43); /* | */
    keyMap.insert(123, 26); /* { */
    keyMap.insert(125, 27); /* } */
    keyMap.insert(58, 39); /* : */
    keyMap.insert(34, 40); /* " */
    keyMap.insert(60, 51); /* < */
    keyMap.insert(62, 52); /* > */
    keyMap.insert(63, 53); /* ? */

    /* function keys */
    keyMap.insert(Qt::Key_F1, 59); /* f1 */
    keyMap.insert(Qt::Key_F2, 60); /* f2 */
    keyMap.insert(Qt::Key_F3, 61); /* f3 */
    keyMap.insert(Qt::Key_F4, 62); /* f4 */
    keyMap.insert(Qt::Key_F5, 63); /* f5 */
    keyMap.insert(Qt::Key_F6, 64); /* f6 */
    keyMap.insert(Qt::Key_F7, 65); /* f7 */
    keyMap.insert(Qt::Key_F8, 66); /* f8 */
    keyMap.insert(Qt::Key_F9, 67); /* f9 */
    keyMap.insert(Qt::Key_F10, 68); /* f10 */
    keyMap.insert(Qt::Key_F11, 87); /* f11 */
    keyMap.insert(Qt::Key_F12, 88); /* f12 */
}

void KeyboardHelper::setMtTracker(MultiTouchTracker *mtTracker)
{
    this->mtTracker = mtTracker;
}

void KeyboardHelper::autoKeyRelease(void)
{
    while (!keyCodeList.isEmpty()) {
        qDebug() << "auto release scancode:" << keyCodeList.last();

        do_qt_keyboard_key_event(KEY_RELEASED, keyCodeList.last());
        keyCodeList.removeLast();
    }

    /* disable multi-touch mode */
    if (get_multi_touch_enable() != MultiTouchTracker::MT_OFF) {
        qDebug() << "disable multi-touch";

        set_multi_touch_enable(MultiTouchTracker::MT_OFF);
        mtTracker->finishTracking();
    }
}

int KeyboardHelper::keyCodeOperation(QKeyEvent *event, int keyCode)
{
    /* keypad and specialKey translation */
    if (!numLockState && (event->modifiers() == (Qt::KeypadModifier | Qt::ShiftModifier))) {
        QMap<int, int>::iterator keypadIter = keypadMap.find(keyCode);
        while (keypadIter != keypadMap.end()) {
            if (keypadIter.key() == keyCode) {
                keyCode = keypadIter.value();
                break;
            }
        }
    }

    if (isSpecialKey(keyCode)) {
        virtio_keyboard_event(224);
    }

    QMap<int, int>::iterator keyMapIter = keyMap.find(keyCode);
    while (keyMapIter != keyMap.end()) {
        if (keyMapIter.key() == keyCode) {
            break;
        }
    }

    if (keyMapIter == keyMap.end()) {
        qWarning() << "unsupported keycode pressed:" << keyCode;
        return -1;
    }

    return keyMapIter.value();
}

bool KeyboardHelper::isSpecialKey(int keyCode)
{
    switch(keyCode) {
        case Qt::Key_PageDown:
        case Qt::Key_PageUp:
        case Qt::Key_Home:
        case Qt::Key_End:
        case Qt::Key_Insert:
        case Qt::Key_Delete:
        case Qt::Key_Up:
        case Qt::Key_Down:
        case Qt::Key_Left:
        case Qt::Key_Right:
            return true;
        default:
            break;
    }

    return false;
}

void KeyboardHelper::pressFilterMtChecking(QKeyEvent *event)
{
    switch(event->key()) {
    case Qt::Key_Alt:
        if (event->modifiers() == (Qt::ControlModifier | Qt::AltModifier)) {
            qDebug() << "enable multi-touch mode: SYMM";
            set_multi_touch_enable(MultiTouchTracker::MT_SYMM);

            mtTracker->leaveTouchPoint(MT_SYMM_MAX_POINT);
        }

        break;
    case Qt::Key_Shift:
        if (event->modifiers() == (Qt::ControlModifier | Qt::ShiftModifier)) {
            qDebug() << "enable multi-touch mode: PARA";
            set_multi_touch_enable(MultiTouchTracker::MT_PARA);
        } else if (event->modifiers() == Qt::ShiftModifier) {
            qDebug() << "enable multi-touch mode: SEPA";
            set_multi_touch_enable(MultiTouchTracker::MT_SEPA);
        }

        break;
    case Qt::Key_Control:
        if (event->modifiers() == Qt::ControlModifier) {
            qDebug() << "enable multi-touch mode: SEPA";
            set_multi_touch_enable(MultiTouchTracker::MT_SEPA);
        } else if (event->modifiers() == (Qt::ControlModifier | Qt::ShiftModifier)) {
            qDebug() << "enable multi-touch mode: PARA";
            set_multi_touch_enable(MultiTouchTracker::MT_PARA);
        }

        break;
    default:
        if (get_multi_touch_enable() != MultiTouchTracker::MT_OFF) {
            qDebug() << "disable multi-touch";

            set_multi_touch_enable(MultiTouchTracker::MT_OFF);
            mtTracker->finishTracking();
        }

        break;
    }
}

void KeyboardHelper::changeCapsLockState(void)
{
    if (get_emul_caps_lock_state() != capsLockState) {
        virtio_keyboard_event(58);
        virtio_keyboard_event(58 | 0x80);
        set_emul_caps_lock_state(get_emul_caps_lock_state() ^ 1);

        qDebug() << "qemu CapsLock state was synchronized with host key value (" <<
               get_emul_caps_lock_state() << ")";
    }
}

void KeyboardHelper::keyPressed(QKeyEvent *event)
{
    const int keyCode = event->key();
    qDebug() << "key pressed:" << keyCode << event->text() <<
        event->nativeScanCode() << event->modifiers() << event->nativeModifiers();

    /* ignore key event only if the display is off */
    if (is_display_off() == true) {
        qDebug() << "ignore key event(" << keyCode << ") while display is off";
        return;
    }

    /* multi-touch checking */
    if (mtTracker != NULL && mtTracker->isTrackingReady() == true) {
        if (get_max_touch_point() > 1) {
            pressFilterMtChecking(event);
        }
        /* fall through */
    }

    /* NumLock or CapsLock key */
    if (keyCode == Qt::Key_NumLock) {
#ifdef CONFIG_WIN32
        if (event->nativeModifiers() == 0x1000200) {
            numLockState = ON;
        } else if (event->nativeModifiers() == 0x1000000) {
            numLockState = OFF;
        }
#else
        if (event->nativeModifiers() == 0) {
            numLockState = ON;
        } else if (event->nativeModifiers() == 16) {
            numLockState = OFF;
        }
#endif
        qDebug() << "num_lock state:" << numLockState << "pressed";
        return;
    } else if (keyCode == Qt::Key_CapsLock) {
#ifdef CONFIG_WIN32
        if (event->nativeModifiers() == 256) {
            capsLockState = ON;
        } else if (event->nativeModifiers() == 0) {
            capsLockState = OFF;
        }
#elif defined(CONFIG_DARWIN)
        capsLockState = ON;
        changeCapsLockState();
#else
        if (event->nativeModifiers() == 18) {
            capsLockState = ON;
        } else if (event->nativeModifiers() == 16) {
            capsLockState = OFF;
        }
#endif
        qDebug() << "caps_lock state(" << capsLockState << ") pressed";
        return;
    }

    /* host NumLock check for sync */
    if ((event->modifiers() & Qt::KeypadModifier)) {
        if (isSpecialKey(keyCode) || keyCode == Qt::Key_Clear) {
            if (!(event->modifiers() & Qt::ShiftModifier)) {
                numLockState = OFF;
            } else {
                numLockState = ON;
            }
        } else {
            if (!((event->modifiers() & Qt::ShiftModifier) ||
                keyCode == 42 || keyCode == 43 || keyCode == 45 || keyCode == 47))
            { /* (42 = *, 43 = +, 45 = -, 47 = /) on keypad */
                numLockState = ON;
            } else {
                numLockState = OFF;
            }
        }
    }

    if (event->key() >= 65 && event->key() <= 90) {
#ifdef CONFIG_WIN32
        if (event->nativeModifiers() & 256) {
#else
        if (event->nativeModifiers() & 0x02) {
#endif
            capsLockState = ON;
        } else {
            capsLockState = OFF;
        }
    }

#ifndef CONFIG_DARWIN
    changeCapsLockState();
#endif

    if (get_emul_num_lock_state() != numLockState) {
        virtio_keyboard_event(69);
        virtio_keyboard_event(69 | 0x80);
        set_emul_num_lock_state(get_emul_num_lock_state() ^ 1);

        qDebug() << "qemu NumLock state was synchronized with host key value (" <<
            get_emul_num_lock_state() << ")";
    }

    int ret = keyCodeOperation(event, keyCode);
    if (ret != -1) {
        /* for auto release */
        keyCodeList.append(ret);
        do_qt_keyboard_key_event(KEY_PRESSED, ret);
#ifdef CONFIG_DARWIN
        if ((event->modifiers() & Qt::ControlModifier) && event->nativeModifiers()) {
            keyReleased(event);
        }
#endif
    }
}

void KeyboardHelper::releaseFilterMtChecking(QKeyEvent *event)
{
    switch(event->key()) {
    case Qt::Key_Alt:
        if (event->modifiers() == Qt::ControlModifier) {
            qDebug() << "enabled multi-touch mode: SYMM -> SEPA";
            set_multi_touch_enable(MultiTouchTracker::MT_SEPA);
        } else {
            qDebug() << "disable multi-touch";

            set_multi_touch_enable(MultiTouchTracker::MT_OFF);
            mtTracker->finishTracking();
        }

        break;
    case Qt::Key_Shift:
        if (event->modifiers() == Qt::ControlModifier) {
            qDebug() << "enabled multi-touch mode: PARA -> SEPA";
            set_multi_touch_enable(MultiTouchTracker::MT_SEPA);
        } else {
            qDebug() << "disable multi-touch";

            set_multi_touch_enable(MultiTouchTracker::MT_OFF);
            mtTracker->finishTracking();
        }

        break;
    case Qt::Key_Control:
        if (event->modifiers() == Qt::ShiftModifier) {
            qDebug() << "enabled multi-touch mode: PARA -> SEPA";
            set_multi_touch_enable(MultiTouchTracker::MT_SEPA);
        } else {
            qDebug() << "disable multi-touch";

            set_multi_touch_enable(MultiTouchTracker::MT_OFF);
            mtTracker->finishTracking();
        }

        break;
    default:
        break;
    }
}

void KeyboardHelper::keyReleased(QKeyEvent *event)
{
    int keyCode = event->key();
    qDebug() << "key released:" <<  event->key() << event->text() <<
        event->nativeScanCode() << event->modifiers() << event->nativeModifiers();

    /* ignore key event only if the display is off */
    if (is_display_off() == true) {
        qDebug() << "ignore key event(" << keyCode << ") while display is off";
        return;
    }

    /* multi-touch checking */
    if (mtTracker != NULL && get_max_touch_point() > 1) {
        releaseFilterMtChecking(event);
        /* fall through */
    }

    /* NumLock or CapsLock key */
    if (keyCode == Qt::Key_NumLock) {
        qDebug() << "num_lock state:" << numLockState << "released";
        return;
    } else if (keyCode == Qt::Key_CapsLock) {
#ifdef CONFIG_DARWIN
        capsLockState = OFF;
        changeCapsLockState();
#endif
        qDebug() << "caps_lock state:" << capsLockState << "released";
        return;
    }

#ifdef CONFIG_LINUX
    /* for keypad keycode translation */
    if (numLockState && event->modifiers() == Qt::KeypadModifier) {
        if (isSpecialKey(keyCode) || keyCode == Qt::Key_Clear) {
            switch(keyCode) {
                case Qt::Key_Delete:
                    keyCode = 46; /* . */
                    break;
                case Qt::Key_Insert:
                    keyCode = 48; /* 0 */
                    break;
                case Qt::Key_End:
                    keyCode = 49; /* 1 */
                    break;
                case Qt::Key_Down:
                    keyCode = 50; /* 2 */
                    break;
                case Qt::Key_PageDown:
                    keyCode = 51; /* 3 */
                    break;
                case Qt::Key_Left:
                    keyCode = 52; /* 4 */
                    break;
                case Qt::Key_Clear:
                    keyCode = 53; /* 5 */
                    break;
                case Qt::Key_Right:
                    keyCode = 54; /* 6 */
                    break;
                case Qt::Key_Home:
                    keyCode = 55; /* 7 */
                    break;
                case Qt::Key_Up:
                    keyCode = 56; /* 8 */
                    break;
                case Qt::Key_PageUp:
                    keyCode = 57; /* 9 */
                    break;
                default:
                    break;
            }
        }
    }
#endif

    const int ret = keyCodeOperation(event, keyCode);
    if (ret != -1) {
        do_qt_keyboard_key_event(KEY_RELEASED, ret);
        /* remove keycode from list */
        keyCodeList.removeOne(ret);
    }
}

KeyboardHelper::~KeyboardHelper()
{
    qDebug("destroy keyboard helper");
}
