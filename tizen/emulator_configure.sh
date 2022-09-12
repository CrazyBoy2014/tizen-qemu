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
    case "$CROSS_PREFIX" in
    x86_64*)
        targetos="CROSS_MINGW64";
    ;;
    *)
        targetos="CROSS_MINGW32";
    ;;
    esac
fi

if [ -z "$TIZEN_SDK_DEV_PATH" ] ; then
    TIZEN_SDK_DEV_PATH=${HOME}/tizen-sdk-dev
fi

if [ ! -z "$CROSS_PREFIX" ] ; then
    if [ -d "$TIZEN_SDK_DEV_PATH/$CROSS_PREFIX" ] ; then
        TIZEN_SDK_DEV_PATH=${TIZEN_SDK_DEV_PATH}/$CROSS_PREFIX
    fi
fi

if [ -d "../.git" ] ; then
    BRANCH=$(git symbolic-ref HEAD | sed -e 's,.*/\(.*\),\1,')
    if [ -d "$TIZEN_SDK_DEV_PATH/$BRANCH" ] ; then
        TIZEN_SDK_DEV_PATH="$TIZEN_SDK_DEV_PATH/$BRANCH"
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

if [ -z ${PKG_CONFIG_LIBDIR} ] ; then
    if [ ! -z "$CROSS_PREFIX" ] ; then
        export PKG_CONFIG_LIBDIR=${TIZEN_SDK_DEV_PATH}/lib/pkgconfig
    fi
fi

# append common options
CONFIGURE_APPEND="
 --target-list=$EMUL_TARGET_LIST
 --prefix=${TIZEN_SDK_DEV_PATH}/installation
 --enable-werror
 --enable-maru
 --enable-yagl
 --enable-vigs
 --enable-qt
 --enable-slirp=git
 --enable-libav
 --enable-libpng
 --enable-virtfs
 --disable-bzip2
 --disable-curl
 --disable-lzo
 --disable-snappy
 --disable-gnutls
 --disable-gcrypt
 --disable-nettle
 --disable-gtk
 --disable-vte
 --disable-vnc
 --disable-spice
 --disable-curses
 --disable-xen
 --disable-tpm
 --disable-sheepdog
 --disable-plugins
 --disable-modules
 --disable-auth-pam
 --disable-sdl
 $CONFIGURE_APPEND"

CONFIGURE_APPEND_WIN="
 --extra-ldflags=-static-libgcc
 --extra-ldflags=-static-libstdc++
 --audio-drv-list=dsound
 --enable-hax
 --enable-whpx
 --extra-cflags=-D__USE_MINGW_ANSI_STDIO=1
 --extra-cflags=-Wno-error=undef
 --extra-cflags=-Wno-error=unknown-pragmas
 --extra-cflags=-Wno-error=stringop-truncation
 --extra-cflags=-Wno-error=redundant-decls"

# append platform specific options
case $targetos in
Linux*)
CONFIGURE_APPEND="
 --extra-cflags=-Wno-error=stringop-truncation
 --extra-ldflags=-rdynamic
 --extra-ldflags=-Wl,-rpath,'\$\$ORIGIN'
 --audio-drv-list=alsa
 --enable-kvm
 $CONFIGURE_APPEND
"
;;
CROSS_MINGW32*)
CONFIGURE_APPEND="
 --cross-prefix=${CROSS_PREFIX}-
 --extra-ldflags=-Wl,--large-address-aware
 $CONFIGURE_APPEND_WIN
 $CONFIGURE_APPEND
"
;;
CROSS_MINGW64*)
CONFIGURE_APPEND="
 --cross-prefix=${CROSS_PREFIX}-
 $CONFIGURE_APPEND_WIN
 $CONFIGURE_APPEND
"
;;
MINGW*)
CONFIGURE_APPEND="
 --cc=gcc
 --cxx=g++
 --extra-ldflags=-Wl,--large-address-aware
 $CONFIGURE_APPEND_WIN
 $CONFIGURE_APPEND
"
# Do not support building Win64 binary on Windows now
;;
Darwin*)
CONFIGURE_APPEND="
 --cc=clang
 --cxx=clang++
 --host-cc=clang
 --extra-cflags=-mmacosx-version-min=10.12
 --extra-cflags=-Wno-error=unknown-warning-option
 --extra-cflags=-Wno-error=mismatched-tags
 --extra-cflags=-Wno-error=deprecated-declarations
 --extra-cflags=-Wno-error=address-of-packed-member
 --extra-cflags=-Wno-error=logical-not-parentheses
 --extra-cflags=-Wno-error=strict-prototypes 
 --extra-ldflags=-Wl,-rpath,'@executable_path'
 --audio-drv-list=coreaudio
 --disable-cocoa
 --enable-hax
 $CONFIGURE_APPEND
"
#--extra-ldflags=-rdynamic
# TODO: we need general GUI for MacOS
# we should use cocoa or sdl
;;
esac

echo ""
echo "##### QEMU configuring for emulator"
echo "##### QEMU configure append:" $CONFIGURE_APPEND
echo "\nConfigure directory:" ${PWD}
exec ../configure $CONFIGURE_APPEND
