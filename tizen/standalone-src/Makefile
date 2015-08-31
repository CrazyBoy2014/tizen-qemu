ifeq ($(wildcard ../../config-host.mak),../../config-host.mak)
include ../../config-host.mak

CXX = g++
EMUL_DIR=../emulator
DIBS_COMMON_DIR=../common
TARGET_EXE += qt5_msgbox$(EXESUF)

# for building qt5_msgbox
QT5_MSGBOX_OBJS = qt5_msgbox
QT5_MSGBOX_CFLAGS = $(QT_CFLAGS)
QT5_MSGBOX_LIBS = $(shell pkg-config --libs Qt5Core Qt5Widgets Qt5Gui)
ifndef CONFIG_DARWIN
QT5_MSGBOX_LIBS += -L/usr/lib/x86_64-linux-gnu/
endif
QT5_MSGBOX_LDFLAGS = $(QT5_MSGBOX_LIBS)
QT5_MSGBOX_TARGET = qt5_msgbox$(EXESUF)

$(QT5_MSGBOX_TARGET): qt5_msgbox.cpp
ifdef CONFIG_WIN32
	$(shell $(WINDRES) qt5_msgbox.rc -O coff -o qt5_msgbox.res)
	$(CXX) -o $(QT5_MSGBOX_OBJS) qt5_msgbox.res $< $(QT5_MSGBOX_CFLAGS) $(QT5_MSGBOX_LDFLAGS)
else
	$(CXX) -o $(QT5_MSGBOX_OBJS) $< $(QT5_MSGBOX_CFLAGS) $(QT5_MSGBOX_LDFLAGS)
endif

all: $(TARGET_EXE)

clean:
	rm -f $(TARGET_EXE)

install: all
# change loading path of dynamic shared libraries on MAC OS X
ifdef CONFIG_DARWIN
	@LIB_LIST="QtWidgets QtGui QtCore"; \
	for target in $(TARGET_DIRS); do \
	case "$$target" in \
	i386-softmmu) \
		BIN_ARR=( qt5_msgbox ); \
		for bin in $${BIN_ARR[@]}; do \
			LIB_ARR=( $$(otool -L $$bin | awk '/\opt\/local\/Library/ { split($$1, lib, "/"); print lib[9]}') ); \
			for lib in $${LIB_ARR[@]}; do \
				[[ $$LIB_LIST =~ $$lib ]] && IS_LIB=true || IS_LIB=false; \
				if [ "$$IS_LIB" == "true" ] ; then \
					install_name_tool -change /opt/local/Library/Frameworks/$$lib.framework/Versions/5/$$lib @loader_path/$$lib $$bin ; \
					echo "$$bin: the loading path of $$lib is changed."; \
				else \
					echo "$$bin: $$lib does not exist in the loading path."; \
				fi; \
			done \
		done \
		;; \
	arm-softmmu) \
		;; \
	esac; \
	done
endif
	cp -pP $(TARGET_EXE) $(EMUL_DIR)/bin

####### for dibs system...
install_dibs: all
# change loading path of dynamic shared libraries on MAC OS X
ifdef CONFIG_DARWIN
	@LIB_LIST="QtWidgets QtGui QtCore"; \
	for target in $(TARGET_DIRS); do \
	case "$$target" in \
	i386-softmmu) \
		BIN_ARR=( qt5_msgbox ); \
		for bin in $${BIN_ARR[@]}; do \
			LIB_ARR=( $$(otool -L $$bin | awk '/\opt\/local\/Library/ { split($$1, lib, "/"); print lib[9]}') ); \
			for lib in $${LIB_ARR[@]}; do \
				[[ $$LIB_LIST =~ $$lib ]] && IS_LIB=true || IS_LIB=false; \
				if [ "$$IS_LIB" == "true" ] ; then \
					install_name_tool -change /opt/local/Library/Frameworks/$$lib.framework/Versions/5/$$lib @loader_path/$$lib $$bin ; \
					echo "$$bin: the loading path of $$lib is changed."; \
				else \
					echo "$$bin: $$lib does not exist in the loading path."; \
				fi; \
			done \
		done \
		;; \
	arm-softmmu) \
		;; \
	esac; \
	done
endif
	cp -pP qt5_msgbox $(DIBS_COMMON_DIR)/bin

endif
