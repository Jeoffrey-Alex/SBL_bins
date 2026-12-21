###################################################################################
# Copyright (c) 2019-2024 AXERA Technology Co., Ltd. All Rights Reserved.    #
# This source file is the property of AXERA Technology Co., Ltd. and         #
# may not be copied or distributed in any isomorphic form without the prior  #
# written consent of AXERA Technology Co., Ltd.                              #
###################################################################################
TOP_HOME_PATH  := $(abspath $(CURDIR)/../..)
CUR_HOME_PATH  := $(abspath $(CURDIR)/..)
TOP_BUILD_PATH := $(TOP_HOME_PATH)/build
CUR_BUILD_PATH := $(CUR_HOME_PATH)/build

include $(TOP_BUILD_PATH)/scripts/color.mk
include $(TOP_BUILD_PATH)/scripts/config.mk
include $(CUR_BUILD_PATH)/config.mak

SBL_BUILD_PATH          := $(CUR_HOME_PATH)/sbl/build/sbl
FDL_BUILD_PATH          := $(CUR_HOME_PATH)/sbl/build/fdl
SD_BUILD_PATH           := $(CUR_HOME_PATH)/sbl/build/sd

ifeq ($(findstring $(PLATFORM), qemu_virt), )
NEXTDIRS := $(SBL_BUILD_PATH)
NEXTDIRS += $(FDL_BUILD_PATH)
NEXTDIRS += $(SD_BUILD_PATH)
endif
# to add

$(FDL_BUILD_PATH).all: $(SBL_BUILD_PATH).all
$(SD_BUILD_PATH).all: $(FDL_BUILD_PATH).all

############################################################################
#	build
############################################################################
NEXTDIRS_ALL     = $(addsuffix .all, $(NEXTDIRS))
NEXTDIRS_CLEAN   = $(addsuffix .clean, $(NEXTDIRS))
NEXTDIRS_INSTALL = $(addsuffix .install, $(NEXTDIRS))

.PHONY: $(NEXTDIRS) $(NEXTDIRS_ALL) $(NEXTDIRS_INSTALL) $(NEXTDIRS_CLEAN)

default: $(NEXTDIRS)

all: $(NEXTDIRS_ALL)
	@echo -e $(GREEN)"\nBuild sbl All Modules success!!\n"  $(DONE)

install: $(NEXTDIRS_INSTALL)
	@echo -e $(GREEN)"\nInstall sbl successfully!!\n"  $(DONE)

clean:	$(NEXTDIRS_CLEAN)
	@echo -e $(GREEN)"\nClean sbl success!!\n"  $(DONE)


$(NEXTDIRS):
	@$(ECHO)
	@$(ECHO) -e $(CYAN)"Entering $@ nextdir" $(DONE)
	@$(MAKE) -C $(basename $@ )

$(NEXTDIRS_ALL):
	@$(ECHO) -e $(CYAN)"Building $(notdir $@)" $(DONE)
	@$(ECHO) -e $(CYAN)"Entering $(basename $(notdir $@)) nextdir..." $(DONE)
	@$(MAKE) -C $(basename $@ ) all MCU_COMPILER_CHOOSE=GCC

$(NEXTDIRS_INSTALL):
	@$(ECHO)
	@$(ECHO) -e $(CYAN)"Entering $(basename $(notdir $@)) nextdir..." $(DONE)
	@$(MAKE) -C $(basename $@ ) install

$(NEXTDIRS_CLEAN):
	@$(ECHO) -e $(CYAN)"Entering $(basename $(notdir $@)) nextdir..." $(DONE)
	@$(MAKE) -C $(basename $@ ) clean
