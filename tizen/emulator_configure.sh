#!/bin/sh

CONFIGURE_APPEND=""
EMUL_TARGET_LIST="x86_64-softmmu"

usage() {
    echo "usage: build.sh [options] [target]"
    echo ""
    echo "target"
    echo "    emulator target, one of: [i386|x86_64|arm|all]. Defaults to \"x86_64\""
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
  i386)
    EMUL_TARGET_LIST="i386-softmmu"
  ;;
  x86_64)
    EMUL_TARGET_LIST="x86_64-softmmu"
  ;;
  arm)
    EMUL_TARGET_LIST="arm-softmmu"
  ;;
  all)
    EMUL_TARGET_LIST="i386-softmmu,x86_64-softmmu,arm-softmmu"
  ;;
  esac
}

while [ "$#" -gt "0" ]
do
    case $1 in
    i386|x86_64|arm|all)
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
        TIZEN_SDK_DEV_PATH=${HOME}/${CROSS_PREFIX}tizen-sdk-dev
    fi
fi

echo "##### checking for os... Host OS $hostos, Target OS $targetos"
echo "##### TIZEN_SDK_DEV_PATH: ${TIZEN_SDK_DEV_PATH}"
echo "$*"

if [ -z "$EMUL_TARGET_LIST" ] ; then
  set_target all
fi

# append common flags
CONFIGURE_APPEND="--target-list=$EMUL_TARGET_LIST --enable-yagl --enable-curl --enable-vigs --enable-maru --enable-qt --enable-libpng --disable-sdl --disable-gtk --disable-vnc --disable-spice --disable-curses --disable-xen $CONFIGURE_APPEND"

if [ -z ${PKG_CONFIG_PATH} ] ; then	# avoid pkg-config bug on Windows
export PKG_CONFIG_PATH=${TIZEN_SDK_DEV_PATH}/distrib/lib/pkgconfig
else
export PKG_CONFIG_PATH=${TIZEN_SDK_DEV_PATH}/distrib/lib/pkgconfig:${PKG_CONFIG_PATH}
fi

case $targetos in
Linux*)
cd ..
echo ""
echo "##### QEMU configuring for emulator"
echo "##### QEMU configure append:" $CONFIGURE_APPEND
exec ./configure \
 --enable-werror \
 --extra-ldflags=-Wl,--export-dynamic \
 --audio-drv-list=alsa \
 --enable-virtfs \
 $CONFIGURE_APPEND \
;;
CROSS_MINGW*)
cd ..
echo ""
echo "##### QEMU configuring for emulator"
echo "##### QEMU configure append:" $CONFIGURE_APPEND
exec ./configure \
 --enable-werror \
 --cross-prefix=$CROSS_PREFIX \
 --extra-ldflags=-Wl,--large-address-aware \
 --extra-ldflags=-Wl,--export-all-symbols \
 --extra-ldflags=-static-libgcc \
 --extra-ldflags=-static-libstdc++ \
 --audio-drv-list=dsound \
 --enable-hax \
 $CONFIGURE_APPEND \
;;
MINGW*)
cd ..
echo ""
echo "##### QEMU configuring for emulator"
echo "##### QEMU configure append:" $CONFIGURE_APPEND
exec ./configure \
 --enable-werror \
 --cc=gcc \
 --cxx=g++ \
 --extra-cflags=-Wno-error=format \
 --extra-cflags=-Wno-error=format-extra-args \
 --extra-cflags=-Wno-error=redundant-decls \
 --extra-ldflags=-Wl,--large-address-aware \
 --extra-ldflags=-Wl,--export-all-symbols \
 --extra-ldflags=-static-libgcc \
 --extra-ldflags=-static-libstdc++ \
 --audio-drv-list=dsound \
 --enable-hax \
 $CONFIGURE_APPEND \
;;
Darwin*)
# FIXME: "-export_dynamic" causes error on old version clang
cd ..
echo ""
echo "##### QEMU configuring for emulator"
echo "##### QEMU configure append:" $CONFIGURE_APPEND
./configure \
 --enable-werror \
 --cc=clang \
 --cxx=clang \
 --extra-cflags=-mmacosx-version-min=10.7 \
 --extra-cflags=-Wno-error=deprecated-declarations \
 --extra-ldflags=-lstdc++ \
 --audio-drv-list=coreaudio \
 --enable-hax \
 --disable-cocoa \
 $CONFIGURE_APPEND \

# --extra-ldflags="-Xlinker -export_dynamic" \
;;
esac
