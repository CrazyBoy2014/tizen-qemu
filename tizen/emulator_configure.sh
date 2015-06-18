#!/bin/sh

if [ -z "$TIZEN_SDK_DEV_PATH" ] ; then
    TIZEN_SDK_DEV_PATH=${HOME}/tizen-sdk-dev
fi

CONFIGURE_APPEND=""
EMUL_TARGET_LIST="i386-softmmu"
SUPPLEMENTS_EN=""

usage() {
    echo "usage: build.sh [options] [target]"
    echo ""
    echo "target"
    echo "    emulator target, one of: [x86|i386|i486|i586|i686|arm|all]. Defaults to \"all\""
    echo ""
    echo "options:"
    echo "-d, --debug"
    echo "    build debug configuration"
    echo "-e|--extra"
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


# OS specific
targetos=`uname -s`
echo "##### checking for os... targetos $targetos"

echo "##### TIZEN_SDK_DEV_PATH: ${TIZEN_SDK_DEV_PATH}"

echo "$*"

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
    -u|-h|--help|--usage)
        usage
        exit 0
    ;;
    supplements)
        SUPPLEMENTS_EN="yes"
    ;;
    *)
        echo "Syntax Error"
        usage
        exit 1
    ;;
    esac
    shift
done

if [ -z "$EMUL_TARGET_LIST" ] ; then
  set_target all
fi

# append common flags
CONFIGURE_APPEND="--target-list=$EMUL_TARGET_LIST --enable-yagl --enable-curl --disable-gtk --disable-quorum"

# for emulator-supplemnts
if test "$SUPPLEMENTS_EN" = "yes" ; then
  CONFIGURE_APPEND="$CONFIGURE_APPEND --disable-vigs"
else
  CONFIGURE_APPEND="$CONFIGURE_APPEND --enable-vigs --enable-maru --enable-libav --enable-libpng"
fi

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
 --disable-vnc \
 --disable-pie \
 --enable-virtfs \
 --disable-xen \
 --enable-qt \
 $CONFIGURE_APPEND \
;;
MINGW*)
cd ..
echo ""
echo "##### QEMU configuring for emulator"
echo "##### QEMU configure append:" $CONFIGURE_APPEND
exec ./configure \
 --enable-werror \
 --extra-cflags=-Wno-error=format \
 --extra-cflags=-Wno-error=format-extra-args \
 --extra-cflags=-Wno-error=redundant-decls \
 --extra-ldflags=-Wl,--large-address-aware \
 --extra-ldflags=-Wl,--export-all-symbols \
 --cc=gcc \
 --audio-drv-list=winwave \
 --enable-hax \
 --disable-vnc \
 --enable-qt \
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
 --extra-cflags=-mmacosx-version-min=10.4 \
 --extra-ldflags=-lstdc++ \
 --audio-drv-list=coreaudio \
 --enable-shm \
 --enable-hax \
 --disable-vnc \
 --disable-cocoa \
 --disable-sdl \
 --enable-qt \
 $CONFIGURE_APPEND \

# --extra-ldflags="-Xlinker -export_dynamic" \
;;
esac
