ifeq ($(wildcard ../../config-host.mak),../../config-host.mak)
include ../../config-host.mak

TARGET_EXE += qt5_msgbox$(EXESUF)

ifdef CONFIG_QT
EMUL_DIR=../emulator
DIBS_COMMON_DIR=../common

# for building qt5_msgbox
$(TARGET_EXE): qt5_msgbox.cpp
ifdef CONFIG_WIN32
	$(shell $(WINDRES) qt5_msgbox.rc -O coff -o qt5_msgbox.res)
	$(CXX) -o $(TARGET_EXE) qt5_msgbox.res $< $(QT_CFLAGS) $(libs_softmmu) -lstdc++
else
	$(CXX) -o $(TARGET_EXE) $< $(QT_CFLAGS) $(libs_softmmu) -lstdc++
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
