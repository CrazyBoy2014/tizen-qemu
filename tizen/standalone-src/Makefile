ifeq ($(wildcard ../../config-host.mak),../../config-host.mak)
include ../../config-host.mak

TARGET_EXE += qt5_msgbox$(EXESUF)

ifdef CONFIG_QT
EMUL_DIR=../emulator
DIBS_COMMON_DIR=../common

# for building qt5_msgbox
QT5_MSGBOX_TARGET = qt5_msgbox$(EXESUF)

$(QT5_MSGBOX_TARGET): qt5_msgbox.cpp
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
