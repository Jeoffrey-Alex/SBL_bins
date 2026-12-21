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
include $(TOP_BUILD_PATH)/version/m57_version.mk
include $(CURDIR)/version.mk
include $(CURDIR)/../common_drv.mak

IMAGE_NAME := sbl_sd
SD_IMAGE_NAME := boot


CPPFLAGS += -DFLASH_TYPE_SD
OBJS += $(DRIVER_PATH)/mmc/sdhci_cdns.o     $(DRIVER_PATH)/mmc/mmc.o        $(DRIVER_PATH)/mmc/axera_mmc.o
OBJS += $(SBL_PATH)/fatfs/diskio.o   $(SBL_PATH)/fatfs/ff.o


OBJS += $(SBL_PATH)/boot/boot.o
OBJS += $(SBL_PATH)/boot/part.o
#OBJS += $(DRIVER_PATH)/secure/rollback.o

ifneq ($(SUPPORT_AB), FALSE)
	CONFIG_MANAGE_AB := TRUE
else ifeq ($(SUPPORT_ONLY_SAFETY_AB), TRUE)
	CONFIG_MANAGE_AB := TRUE
endif
ifeq ($(CONFIG_MANAGE_AB), TRUE)
OBJS += $(SBL_PATH)/boot/android_bootloader_message.o  $(SBL_PATH)/boot/android_ab.o  $(SBL_PATH)/boot/android_ab_manage.o
OBJS += $(SBL_PATH)/boot/android_cmd_abc.o  $(SBL_PATH)/boot/android_cmd_bcb.o
endif

OBJS +=  $(SBL_PATH)/main.o

ifeq ($(CONFIG_MANAGE_AB), TRUE)
CPPFLAGS += -DCONFIG_MANAGE_AB
endif

CPPFLAGS += -DPRODUCT_SBL
CPPFLAGS += -DPRODUCT_SBL_BOOT
override CORE := CORE0
CPPFLAGS += -DCURRENT_CORE0

ifeq ($(BUILD_SAFETY_DEBUG), TRUE)
CPPFLAGS += -DSAFETY_DEBUG
endif

ifneq ($(filter y yes, $(debug)),)
CPPFLAGS += -DDEBUG
endif

#ifeq ($(SECURE_DEBUG), TRUE)
#OBJS += $(DRIVER_PATH)/secure/secure_debug.o
#CPPFLAGS += -DSUPPORT_SECURE_DEBUG
#endif

ifeq ($(SUPPORT_COMMON_ADC_DRIVER), TRUE)
CPPFLAGS += -DSUPPORT_COMMON_ADC_DRIVER
endif

ifeq ($(SUPPORT_ATF), TRUE)
CPPFLAGS += -DSUPPORT_ATF
ifeq ($(SUPPORT_OPTEE), TRUE)
CPPFLAGS += -DSUPPORT_OPTEE
endif
endif


DEPS := $(patsubst %.o,%.d,$(OBJS))

IMAGE_LDS := $(BOARD_PATH)/mcu.lds
AUTO_LDS  := $(BOARD_PATH)/mcu_auto.lds
AUTO_CONF := $(BOARD_PATH)/mcu_auto.conf

IMAGE_BIN := $(IMAGE_NAME).bin

AES_KEY          := $(TOP_HOME_PATH)/tools/imgsign/aes-256.key
IMGSIGN_SCRIPT   := $(TOP_BUILD_PATH)/scripts/imgsign/sbl_sign.py
IMGAES_SCRIPT    := $(TOP_BUILD_PATH)/scripts/imgsign/img_aes.py
HSM_FW_BIN       := $(TOP_BUILD_PATH)/scripts/imgsign/eip130_fw.bin
SECURITY_ATTR    := 0
CAPABILITY       := 0x3F57FE
ifeq ($(strip $(SIGN_USE_RSA3072)),TRUE)
RSA_PRIKEY       := $(TOP_HOME_PATH)/tools/imgsign/key_3072/private.pem
RSA_PUBKEY       := $(TOP_HOME_PATH)/tools/imgsign/key_3072/pubkey.pem
SECURITY_ATTR    := 0x1
else
RSA_PRIKEY       := $(TOP_HOME_PATH)/tools/imgsign/private.pem
RSA_PUBKEY       := $(TOP_HOME_PATH)/tools/imgsign/public.pem
endif
ifeq ($(SUPPORT_GZIPD), TRUE)
CAPABILITY       := 0x7F57FE
endif
ifeq ($(CONFIG_MANAGE_AB), TRUE)
CAPABILITY := $(shell printf "0x%X" $$(( $(CAPABILITY) | 0x40000000 )))
endif

ifeq ($(strip $(SECURE_BOOT)),TRUE)
SECURITY_ATTR := $(shell echo $$(( $(SECURITY_ATTR) | 0x2 )))
CPPFLAGS += -DSECURE_BOOT_ENABLE
endif

#ifeq ($(strip $(ENABLE_ANTIROLLBACK)),TRUE)
#CPPFLAGS += -DCONFIG_ROLLBACK_CHECK=1
#endif

SD_SIGN_IMG      := $(SD_IMAGE_NAME).bin
SD_ENC_SIGN_IMG  := $(SD_IMAGE_NAME)_enc.bin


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


define convert_to_hex
$(shell \
input=$(1); \
num=$$(echo "$$input" | sed 's/[^0-9]//g'); \
unit=$$(echo "$$input" | sed 's/[0-9]//g' | tr 'a-z' 'A-Z'); \
if [ "$$unit" = "K" ]; then \
	bytes=$$(($$num * 1024)); \
elif [ "$$unit" = "M" ]; then \
	bytes=$$(($$num * 1024 * 1024)); \
elif [ "$$unit" = "G" ]; then \
	bytes=$$(($$num * 1024 * 1024 * 1024)); \
else \
	bytes=$$num; \
fi; \
printf "0x%X" $$bytes; \
)
endef

PARTS_JSON := $(TOP_BUILD_PATH)/platforms/$(VENDOR)/$(PLATFORM)/$(PARTITIONS_JSON)
get_partition_size = $(shell python3 $(TOP_BUILD_PATH)/scripts/get_partition_size.py -f $(PARTS_JSON) -p $(1))
extract_partition_size = $(shell echo $$(echo "$(1)" | awk -F ':' '{print $$2}' | sed 's/ //g'))

SPL_SIZE_INFO  := $(call get_partition_size,spl_a)
SPL_SIZE       := $(call extract_partition_size,$(SPL_SIZE_INFO))
SPL_SIZE_HEX   := $(call convert_to_hex,$(SPL_SIZE))

RTOS_SIZE_INFO := $(call get_partition_size,rtos_a)
RTOS_SIZE      := $(call extract_partition_size,$(RTOS_SIZE_INFO))
RTOS_SIZE_HEX  := $(call convert_to_hex,$(RTOS_SIZE))

CPPFLAGS += -DCONFIG_SIZE_PARTITION_SPL=$(SPL_SIZE_HEX)  -DCONFIG_SIZE_PARTITION_RTOS=$(RTOS_SIZE_HEX)

VERSION_HEADER := $(SBL_PATH)/include/revision.h

default: all

all: prepare $(IMAGE_BIN)

prepare:
	@$(ECHO)
	@$(ECHO) -e $(GREEN) "Preparing..." $(DONE)
	@$(MKDIR) $(BUILD_OUTDIR)
	@$(ECHOF) "#define PRODUCT_SW_VERSION $(PRODUCT_SW_VERSION)" > $(VERSION_HEADER)

$(IMAGE_BIN): $(AUTO_CONF) $(AUTO_LDS) $(OBJS)
	$(LD) $(OBJS) -o     $(BUILD_OUTDIR)/$(IMAGE_NAME).elf -Map $(BUILD_OUTDIR)/$(IMAGE_NAME).map  $(LDFLAGS)
	$(OBJCOPY) -O binary $(BUILD_OUTDIR)/$(IMAGE_NAME).elf   $(BUILD_OUTDIR)/$(IMAGE_BIN)
	$(OBJDUMP) -D -S     $(BUILD_OUTDIR)/$(IMAGE_NAME).elf > $(BUILD_OUTDIR)/$(IMAGE_NAME).dis
	$(RM) $(AUTO_CONF) $(AUTO_LDS) $(OBJS) $(DEPS) $(VERSION_HEADER)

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
	$(CP) $(BUILD_OUTDIR)/$(IMAGE_NAME).elf $(IMAGE_OUTDIR)/debug/
	$(CP) $(BUILD_OUTDIR)/$(IMAGE_NAME).map $(IMAGE_OUTDIR)/debug/
	$(CP) $(BUILD_OUTDIR)/$(IMAGE_NAME).dis $(IMAGE_OUTDIR)/debug/
	@python3 $(IMGSIGN_SCRIPT) -i $(BUILD_OUTDIR)/$(IMAGE_BIN) -o $(IMAGE_OUTDIR)/$(SD_SIGN_IMG) -prv $(RSA_PRIKEY) -pub $(RSA_PUBKEY) -fw $(HSM_FW_BIN) -t $(TOP_HOME_PATH)/tools/ax_gzip_tool/ax_gzip -cap $(CAPABILITY) -sec $(SECURITY_ATTR) -flash "NAND_4K" -partitions $(PARTS_JSON)
ifeq ($(ENABLE_CIPHER), TRUE)
	@python3 $(IMGAES_SCRIPT) -i $(IMAGE_OUTDIR)/$(SD_SIGN_IMG) -o $(IMAGE_OUTDIR)/$(SD_ENC_SIGN_IMG) -k $(AES_KEY) -sbl
	$(CP)    $(IMAGE_OUTDIR)/$(SD_ENC_SIGN_IMG)  $(IMAGE_OUTDIR)/$(SD_SIGN_IMG)
endif

clean:
	$(RM) $(AUTO_CONF) $(AUTO_LDS) $(OBJS) $(DEPS)
	$(RM) $(BUILD_OUTDIR)/$(IMAGE_NAME).elf $(BUILD_OUTDIR)/$(IMAGE_NAME).map $(BUILD_OUTDIR)/$(IMAGE_NAME).dis $(BUILD_OUTDIR)/$(IMAGE_BIN)

.PHONY:  clean


-include $(DEPS)
-include $(AUTO_CONF)
