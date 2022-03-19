#!/bin/bash -xe
#!/bin/sh -xe

# test
test() 
{
    TIZEN_PLATFORM_VER="6.5"
    QEMU_VERSION="5.0.1.2"
    BUILD_TARGET="ubuntu-64"
    # emulator
    EMULATOR_COMMON_DIR=./package/$TIZEN_PLATFORM_VER-emulator-qemu-common.package.${TARGET_OS}/data/platforms/tizen-$TIZEN_PLATFORM_VER/common
    # we have nothing for common now
    EMULATOR_X86_DIR=./package/$TIZEN_PLATFORM_VER-emulator-qemu-x86.package.${TARGET_OS}/data/platforms/tizen-$TIZEN_PLATFORM_VER/common
    mkdir -p ./tizen_test_binaries/

    UNZIP_PATH=`which unzip`
    if $UNZIP_PATH==""
    then
        echo "Install unzip utility"
        echo "sudo apt install unzip"
        exit
    fi

    $UNZIP_PATH $TIZEN_PLATFORM_VER-emulator-qemu-x86_${QEMU_VERSION}_${BUILD_TARGET}.zip -d ./tizen_test_binaries/
    # Save orignal emulator.
    cp -pPR $HOME/tizen-studio/platforms/tizen-$TIZEN_PLATFORM_VER/common/emulator $HOME/tizen-studio/platforms/tizen-$TIZEN_PLATFORM_VER/common/emulator_ORGINAL 
    
    cp -pPR ./tizen_test_binaries/data/platforms/tizen-$TIZEN_PLATFORM_VER/common/emulator $HOME/tizen-studio/platforms/tizen-$TIZEN_PLATFORM_VER/common/ 

    # kill existing emulator manager
    #pkill -f emulator-manager

    BASH_BIN=`which bash`
	# Launch Tizen Emulator
    echo "Launch Tizen Emulator.."
    $BASH_BIN $HOME/tizen-studio/tools/emulator/bin/emulator-manager
}


test

echo "cleaning up.."
rm -rf $HOME/tizen-studio/platforms/tizen-$TIZEN_PLATFORM_VER/common/emulator
mv $HOME/tizen-studio/platforms/tizen-$TIZEN_PLATFORM_VER/common/emulator_ORGINAL $HOME/tizen-studio/platforms/tizen-$TIZEN_PLATFORM_VER/common/emulator
rm -rf $HOME/tizen-studio/platforms/tizen-$TIZEN_PLATFORM_VER/common/emulator_ORGINAL
rm -rf ./tizen_test_binaries/
echo "test success"
