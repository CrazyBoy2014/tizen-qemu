ifeq ($(wildcard ../../config-host.mak),../../config-host.mak)
include ../../config-host.mak

TARGET_EXE += qt5_msgbox$(EXESUF)

ifdef CONFIG_QT
EMUL_DIR=../emulator

BUILD_DIR=../..

COMMON_FLAGS=$(QT_CFLAGS) $(QEMU_INCLUDES) $(libs_softmmu) -DQT_NO_OPENGL -lstdc++

# for building qt5_msgbox
$(TARGET_EXE): $(SRC_PATH)/tizen/standalone-src/qt5_msgbox.cpp
ifdef CONFIG_WIN32
	$(shell $(WINDRES) $(SRC_PATH)/tizen/standalone-src/qt5_msgbox.rc -I$(BUILD_DIR) -O coff -o qt5_msgbox.res)
	$(CXX) -o $(TARGET_EXE) qt5_msgbox.res $< $(COMMON_FLAGS)
endif
ifdef CONFIG_DARWIN
	$(CXX) -o $(TARGET_EXE) $< $(COMMON_FLAGS) -Wl,-rpath,'@executable_path'
endif
ifdef CONFIG_LINUX
	$(CXX) -o $(TARGET_EXE) $< $(COMMON_FLAGS) -Wl,-rpath,'$$ORIGIN'
endif

all: $(TARGET_EXE)

clean:
	rm -f $(TARGET_EXE)

install: all
	cp -pP $(TARGET_EXE) $(EMUL_DIR)/bin

else
all:
#nothing to do

install:
#nothing to do

clean:
#nothing to do

endif # CONFIG_QT

else
all:
	@echo "Please call configure before running make!"
	@exit 1
endif
