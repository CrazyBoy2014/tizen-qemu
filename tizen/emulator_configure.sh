#!/bin/sh

CONFIGURE_APPEND=""
EMUL_TARGET_LIST="i386-softmmu"

usage() {
    echo "usage: build.sh [options] [target]"
    echo ""
    echo "target"
    echo "    emulator target, one of: [x86|i386|i486|i586|i686|arm|all]. Defaults to \"all\""
    echo ""
    echo "options:"
    echo "-d, --debug"
    echo "    build debug configuration"
    echo "-e|--extra EXTRA"
    echo "    extra options for QEMU configure"
    echo "-p|--cross-prefix CROSS_PREFIX"
    echo "    extra options for QEMU configure"
    echo "-u|-h|--help|--usage"
    echo "    display this help message and exit"
}

set_target() {
  case "$1" in
  x86|i386|i486|i586|i686)
    EMUL_TARGET_LIST="i386-softmmu"
  ;;
  arm)
    EMUL_TARGET_LIST="arm-softmmu"
  ;;
  all)
#    EMUL_TARGET_LIST="i386-softmmu,arm-softmmu"
    EMUL_TARGET_LIST="i386-softmmu"
  ;;
  esac
}

while [ "$#" -gt "0" ]
do
    case $1 in
    x86|i386|i486|i586|i686|arm|all)
        set_target $1
    ;;
    -d|--debug)
        CONFIGURE_APPEND="$CONFIGURE_APPEND --enable-debug"
    ;;
    -e|--extra)
        shift
        CONFIGURE_APPEND="$CONFIGURE_APPEND $1"
    ;;
    -p|--cross-prefix)
        shift
        CROSS_PREFIX="$1"
    ;;
    -u|-h|--help|--usage)
        usage
        exit 0
    ;;
    *)
        echo "Syntax Error"
        usage
        exit 1
    ;;
    esac
    shift
done

hostos=`uname -s`
if [ -z "$CROSS_PREFIX" ] ; then
    targetos=$hostos
else
    # FIXME
    targetos="CROSS_MINGW";
fi

if [ -z "$TIZEN_SDK_DEV_PATH" ] ; then
    if [ -z "$CROSS_PREFIX" ] ; then
        TIZEN_SDK_DEV_PATH=${HOME}/tizen-sdk-dev
    else
        TIZEN_SDK_DEV_PATH=${HOME}/tizen-sdk-dev/$CROSS_PREFIX
    fi
fi

if [ ! -z "$EXTRA_CFLAGS" ] ; then
        CONFIGURE_APPEND="$CONFIGURE_APPEND --extra-cflags=$EXTRA_CFLAGS"
fi

if [ ! -z "$EXTRA_LDFLAGS" ] ; then
        CONFIGURE_APPEND="$CONFIGURE_APPEND --extra-ldflags=$EXTRA_LDFLAGS"
fi

echo "##### checking for os... Host OS $hostos, Target OS $targetos"
echo "##### TIZEN_SDK_DEV_PATH: ${TIZEN_SDK_DEV_PATH}"
echo "$*"

# avoid pkg-config bug on Windows
if [ -z ${PKG_CONFIG_PATH} ] ; then
export PKG_CONFIG_PATH=${TIZEN_SDK_DEV_PATH}/lib/pkgconfig
else
export PKG_CONFIG_PATH=${TIZEN_SDK_DEV_PATH}/lib/pkgconfig:${PKG_CONFIG_PATH}
fi

# append common options
CONFIGURE_APPEND="
 --target-list=$EMUL_TARGET_LIST
 --enable-werror
 --enable-maru
 --enable-yagl
 --enable-vigs
 --enable-qt
 --enable-libav
 --enable-libpng
 --enable-virtfs
 --enable-java-ui
 --disable-curl
 --disable-lzo
 --disable-snappy
 --disable-gtk
 --disable-vnc
 --disable-spice
 --disable-curses
 --disable-xen
 --disable-quorum
 $CONFIGURE_APPEND"

# append platform specific options
case $targetos in
Linux*)
CONFIGURE_APPEND="
 --extra-ldflags=-Wl,--export-dynamic
 --audio-drv-list=alsa
 --disable-vnc
 --disable-pie
 --enable-virtfs
 --disable-xen
 --enable-sdl
 $CONFIGURE_APPEND
"
;;
CROSS_MINGW*)
CONFIGURE_APPEND="
 --cross-prefix=${CROSS_PREFIX}-
 --extra-ldflags=-Wl,--large-address-aware
 --extra-ldflags=-Wl,--export-all-symbols
 --audio-drv-list=winwave
 --enable-hax
 --enable-virtfs
 --disable-vnc
 --enable-sdl
 $CONFIGURE_APPEND
"
;;
MINGW*)
# Some "-Wno-error" is requisite for legacy MinGW (not MinGW-w64)
CONFIGURE_APPEND="
 --cc=gcc
 --extra-cflags=-Wno-error=format
 --extra-cflags=-Wno-error=format-extra-args
 --extra-cflags=-Wno-error=redundant-decls
 --extra-ldflags=-Wl,--large-address-aware
 --extra-ldflags=-Wl,--export-all-symbols
 --audio-drv-list=winwave
 --enable-hax
 --enable-virtfs
 --disable-vnc
 --enable-sdl
 $CONFIGURE_APPEND
"
;;
Darwin*)
CONFIGURE_APPEND="
 --cc=clang
 --cxx=clang
 --extra-cflags=-mmacosx-version-min=10.4
 --extra-ldflags=-lstdc++
 --audio-drv-list=coreaudio
 --enable-shm
 --enable-hax
 --enable-virtfs
 --disable-vnc
 --disable-cocoa
 --disable-sdl
 $CONFIGURE_APPEND
"
# FIXME: "-export_dynamic" causes error on old version clang
# --extra-ldflags="-Xlinker -export_dynamic" \
;;
esac

cd ..
echo ""
echo "##### QEMU configuring for emulator"
echo "##### QEMU configure append:" $CONFIGURE_APPEND
exec ./configure $CONFIGURE_APPEND
