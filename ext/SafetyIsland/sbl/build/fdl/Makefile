###################################################################################
# Copyright (c) 2019-2024 AXERA Technology Co., Ltd. All Rights Reserved.    #
# This source file is the property of AXERA Technology Co., Ltd. and         #
# may not be copied or distributed in any isomorphic form without the prior  #
# written consent of AXERA Technology Co., Ltd.                              #
###################################################################################

TOP_HOME_PATH  := $(abspath $(CURDIR)/../../../..)
CUR_HOME_PATH  := $(abspath $(CURDIR)/../../..)
TOP_BUILD_PATH := $(TOP_HOME_PATH)/build
CUR_BUILD_PATH := $(CUR_HOME_PATH)/build
BOARD_PATH     := $(CUR_HOME_PATH)/board
DRIVER_PATH    := $(CUR_HOME_PATH)/driver
SBL_PATH       := $(CUR_HOME_PATH)/sbl


include $(TOP_BUILD_PATH)/scripts/color.mk
include $(TOP_BUILD_PATH)/scripts/config.mk
include $(CUR_BUILD_PATH)/config.mak
include $(CURDIR)/config.mak
include $(CURDIR)/../common_drv.mak

FDL1_IMAGE_NAME := fdl1


OBJS += $(DRIVER_PATH)/usb/fdl_usb_driver.o
OBJS += $(DRIVER_PATH)/can/can-uclass.o     $(DRIVER_PATH)/can/flexcan-dm.o $(DRIVER_PATH)/can/flexcan.o

OBJS += $(SBL_PATH)/fdl/fdl_uart.o   $(SBL_PATH)/fdl/fdl_channel.o \
		$(SBL_PATH)/fdl/fdl_engine.o $(SBL_PATH)/fdl/fdl_frame.o
OBJS += $(SBL_PATH)/fdl/fdl_usb.o
OBJS += $(SBL_PATH)/fdl/fdl_can.o

OBJS +=  $(SBL_PATH)/main.o


CPPFLAGS += -DPRODUCT_SBL
CPPFLAGS += -DPRODUCT_SBL_DL
override CORE := CORE0
CPPFLAGS += -DCURRENT_CORE0

ifeq ($(BUILD_SAFETY_DEBUG), TRUE)
CPPFLAGS += -DSAFETY_DEBUG
endif

ifeq ($(SUPPORT_COMMON_ADC_DRIVER), TRUE)
CPPFLAGS += -DSUPPORT_COMMON_ADC_DRIVER
endif


DEPS := $(patsubst %.o,%.d,$(OBJS))

IMAGE_LDS      := $(BOARD_PATH)/mcu.lds
AUTO_LDS       := $(BOARD_PATH)/mcu_auto.lds
AUTO_CONF      := $(BOARD_PATH)/mcu_auto.conf

FDL1_IMAGE_BIN := $(FDL1_IMAGE_NAME).bin

IMGSIGN_SCRIPT        := $(TOP_BUILD_PATH)/scripts/imgsign/sbl_sign.py
FDL1_SIGN_IMG         := $(FDL1_IMAGE_NAME)_signed.img
FDL1_SECURITY_ATTR    := 0
ifeq ($(strip $(SIGN_USE_RSA3072)),TRUE)
FDL1_RSA_PRIKEY       := $(TOP_HOME_PATH)/tools/imgsign/key_3072/private.pem
FDL1_RSA_PUBKEY       := $(TOP_HOME_PATH)/tools/imgsign/key_3072/pubkey.pem
FDL1_SECURITY_ATTR    := 0x1
else
FDL1_RSA_PRIKEY       := $(TOP_HOME_PATH)/tools/imgsign/private.pem
FDL1_RSA_PUBKEY       := $(TOP_HOME_PATH)/tools/imgsign/public.pem
endif
FDL1_CAPABILITY       := 0

ifeq ($(PLATFORM), qemu_virt)
CPPFLAGS += -DBOARD_QEMU
BOARD_CFG_FILE=$(BOARD_PATH)/include/sbl/sbl_qemu.h
else ifeq ($(PLATFORM), fpga)
CPPFLAGS += -DBOARD_HAPS
BOARD_CFG_FILE=$(BOARD_PATH)/include/sbl/sbl_haps.h
else ifeq ($(PLATFORM), zebu)
CPPFLAGS += -DBOARD_ZEBU
BOARD_CFG_FILE=$(BOARD_PATH)/include/sbl/sbl_zebu.h
else ifneq ($(findstring evb, $(PLATFORM)), )
CPPFLAGS += -DBOARD_DEMO
ifeq ($(BUILD_SAFETY_DEBUG), TRUE)
BOARD_CFG_FILE=$(BOARD_PATH)/include/sbl/debug_sbl_demo.h
else
BOARD_CFG_FILE=$(BOARD_PATH)/include/sbl/sbl_demo.h
endif
else ifneq ($(findstring demo, $(PLATFORM)), )
CPPFLAGS += -DBOARD_DEMO
ifeq ($(BUILD_SAFETY_DEBUG), TRUE)
BOARD_CFG_FILE=$(BOARD_PATH)/include/sbl/debug_sbl_demo.h
else
BOARD_CFG_FILE=$(BOARD_PATH)/include/sbl/sbl_demo.h
endif
else
CPPFLAGS += -DBOARD_DEMO
ifeq ($(BUILD_SAFETY_DEBUG), TRUE)
BOARD_CFG_FILE=$(BOARD_PATH)/include/sbl/debug_sbl_demo.h
else
BOARD_CFG_FILE=$(BOARD_PATH)/include/sbl/sbl_demo.h
endif
endif

BUILD_OUTDIR  :=$(CUR_BUILD_PATH)/out/$(PLATFORM)/images
IMAGE_OUTDIR  :=$(TOP_BUILD_PATH)/out/$(PLATFORM)/images/SafetyIsland

LDFLAGS   += -T $(AUTO_LDS)
LDFLAGS   += -L $(shell dirname `$(CC) -print-libgcc-file-name`)  -lgcc
LDPPFLAGS += -DCPUDIR=$(BOARD_PATH) \
			 -DCONFIG_ROM_BASE=$(CONFIG_ROM_BASE) -DCONFIG_ROM_MAX_SIZE=$(CONFIG_ROM_MAX_SIZE) \
			 -DCONFIG_SPL_TEXT_BASE=$(CONFIG_SPL_TEXT_BASE) -DCONFIG_SPL_MAX_SIZE=$(CONFIG_SPL_MAX_SIZE) \
			 -DCONFIG_SPL_BSS_START_ADDR=$(CONFIG_SPL_BSS_START_ADDR) -DCONFIG_SPL_BSS_MAX_SIZE=$(CONFIG_SPL_BSS_MAX_SIZE)


default: all

all: prepare $(FDL1_IMAGE_BIN)

prepare:
	@$(ECHO)
	@$(ECHO) -e $(GREEN) "Preparing..." $(DONE)
	@$(MKDIR) $(BUILD_OUTDIR)

$(FDL1_IMAGE_BIN): $(AUTO_CONF) $(AUTO_LDS) $(OBJS)
	$(LD) $(OBJS) -o     $(BUILD_OUTDIR)/$(FDL1_IMAGE_NAME).elf -Map $(BUILD_OUTDIR)/$(FDL1_IMAGE_NAME).map  $(LDFLAGS)
	$(OBJCOPY) -O binary $(BUILD_OUTDIR)/$(FDL1_IMAGE_NAME).elf   $(BUILD_OUTDIR)/$(FDL1_IMAGE_BIN)
	$(OBJDUMP) -D -S     $(BUILD_OUTDIR)/$(FDL1_IMAGE_NAME).elf > $(BUILD_OUTDIR)/$(FDL1_IMAGE_NAME).dis
	$(RM) $(AUTO_CONF) $(AUTO_LDS) $(OBJS) $(DEPS)

$(AUTO_CONF):
	@$(ECHOF) "# Automatically generated file; DO NOT EDIT." >> $(AUTO_CONF)
	@$(ECHOF) "CONFIG_ROM_BASE=$(shell cat $(BOARD_CFG_FILE)           | grep "#define CONFIG_ROM_BASE"           | awk '{print $$3}')" >> $(AUTO_CONF)
	@$(ECHOF) "CONFIG_ROM_MAX_SIZE=$(shell cat $(BOARD_CFG_FILE)       | grep "#define CONFIG_ROM_MAX_SIZE"       | awk '{print $$3}')" >> $(AUTO_CONF)
	@$(ECHOF) "CONFIG_SPL_TEXT_BASE=$(shell cat $(BOARD_CFG_FILE)      | grep "#define CONFIG_$(CORE)_SPL_TEXT_BASE"      | awk '{print $$3}')" >> $(AUTO_CONF)
	@$(ECHOF) "CONFIG_SPL_MAX_SIZE=$(shell cat $(BOARD_CFG_FILE)       | grep "#define CONFIG_$(CORE)_SPL_MAX_SIZE"       | awk '{print $$3}')" >> $(AUTO_CONF)
	@$(ECHOF) "CONFIG_SPL_BSS_START_ADDR=$(shell cat $(BOARD_CFG_FILE) | grep "#define CONFIG_$(CORE)_SPL_BSS_START_ADDR" | awk '{print $$3}')" >> $(AUTO_CONF)
	@$(ECHOF) "CONFIG_SPL_BSS_MAX_SIZE=$(shell cat $(BOARD_CFG_FILE)   | grep "#define CONFIG_$(CORE)_SPL_BSS_MAX_SIZE"   | awk '{print $$3}')" >> $(AUTO_CONF)

$(AUTO_LDS):
	 $(CC) -E $(LDPPFLAGS) -P  -<$(IMAGE_LDS) -o $(AUTO_LDS)

install:
	@$(ECHO) -e $(GREEN) "Installing..." $(DONE)
	@$(MKDIR) $(IMAGE_OUTDIR)
	@$(MKDIR) $(IMAGE_OUTDIR)/debug
	$(RM) $(AUTO_CONF) $(AUTO_LDS) $(OBJS) $(DEPS)
	$(CP) $(BUILD_OUTDIR)/$(FDL1_IMAGE_NAME).elf $(IMAGE_OUTDIR)/debug/
	$(CP) $(BUILD_OUTDIR)/$(FDL1_IMAGE_NAME).map $(IMAGE_OUTDIR)/debug/
	$(CP) $(BUILD_OUTDIR)/$(FDL1_IMAGE_NAME).dis $(IMAGE_OUTDIR)/debug/
	$(CP) $(BUILD_OUTDIR)/$(FDL1_IMAGE_BIN)      $(IMAGE_OUTDIR)/$(FDL1_IMAGE_BIN)
	@python3 $(IMGSIGN_SCRIPT) -i $(BUILD_OUTDIR)/$(FDL1_IMAGE_BIN) -o $(IMAGE_OUTDIR)/$(FDL1_SIGN_IMG) -prv $(FDL1_RSA_PRIKEY) -pub $(FDL1_RSA_PUBKEY) -cap $(FDL1_CAPABILITY) -sec $(FDL1_SECURITY_ATTR)

clean:
	$(RM) $(AUTO_CONF) $(AUTO_LDS) $(OBJS) $(DEPS)
	$(RM) $(BUILD_OUTDIR)/$(FDL1_IMAGE_NAME).elf $(BUILD_OUTDIR)/$(FDL1_IMAGE_NAME).map $(BUILD_OUTDIR)/$(FDL1_IMAGE_NAME).dis $(BUILD_OUTDIR)/$(FDL1_IMAGE_BIN)

.PHONY:  clean


-include $(DEPS)
-include $(AUTO_CONF)
