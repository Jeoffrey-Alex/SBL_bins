###################################################################################
# Copyright (c) 2019-2026 AXERA Technology Co., Ltd. All Rights Reserved.    #
# This source file is the property of AXERA Technology Co., Ltd. and         #
# may not be copied or distributed in any isomorphic form without the prior  #
# written consent of AXERA Technology Co., Ltd.                              #
###################################################################################

OBJS += $(BOARD_PATH)/vectors.o $(BOARD_PATH)/start.o $(BOARD_PATH)/lowlevel_init.o $(BOARD_PATH)/crt0.o $(BOARD_PATH)/mpu.o
OBJS += $(DRIVER_PATH)/common/cmn.o $(DRIVER_PATH)/core/arm_r5.o $(DRIVER_PATH)/core/core.o

OBJS += $(DRIVER_PATH)/uart/uart.o  $(DRIVER_PATH)/uart/printf.o
OBJS += $(DRIVER_PATH)/timer/timer.o
OBJS += $(DRIVER_PATH)/axdma/axdma.o

OBJS += $(DRIVER_PATH)/pinmux/pinmux.o $(DRIVER_PATH)/gpio/gpio.o

OBJS += $(DRIVER_PATH)/wdt/wdt.o     $(DRIVER_PATH)/gzipd/ax_gzipd_drv.o

OBJS += $(DRIVER_PATH)/efuse/efuse_drv.o

ifeq ($(SUPPORT_COMMON_ADC_DRIVER), TRUE)
OBJS += $(DRIVER_PATH)/adc/ax_adc.o
CPPFLAGS += -I $(DRIVER_PATH)/adc/
endif

OBJS += $(SBL_PATH)/trace/trace.o     $(SBL_PATH)/board/board.o

OBJS += $(DRIVER_PATH)/secure/hsm_drv.o $(DRIVER_PATH)/secure/secure.o

OBJS += $(DRIVER_PATH)/remap/remap.o


CPPFLAGS +=  -O1 -g -Wall -MMD -MP -fno-builtin -fno-common -Werror
CPPFLAGS += -ffunction-sections -fdata-sections
LDFLAGS  += --gc-sections

CPPFLAGS +=  -I $(BOARD_PATH)/include  \
			 -I $(DRIVER_PATH)/include \
			 -I $(DRIVER_PATH)/dmaper  \
			 -I $(SBL_PATH)/include



ifneq ($(DDR_INIT_ON_SPL), TRUE)
OBJS += $(DRIVER_PATH)/ddr/ddr_init.o $(DRIVER_PATH)/ddr/ddrmc_init.o  $(DRIVER_PATH)/ddr/ddrmc_common.o \
		$(DRIVER_PATH)/ddr/ddrmc_lpddr4_tmg_cfg.o  $(DRIVER_PATH)/ddr/ddrmc_init_train.o $(DRIVER_PATH)/ddr/ddr_scan.o $(DRIVER_PATH)/ddr/ddr_eye.o
endif

ifneq ($(DDR_INIT_ON_SPL), TRUE)
CPPFLAGS += -DDDRMC_INIT_EN
ifneq ($(ddr_loglevel),)
CPPFLAGS += -DTEST_DEBUG_LOG_LEVEL=$(ddr_loglevel)
else
ifeq ($(BUILD_SAFETY_DEBUG), TRUE)
CPPFLAGS += -DTEST_DEBUG_LOG_LEVEL=3
endif
endif
ifeq ($(BUILD_SAFETY_DEBUG), TRUE)
CPPFLAGS += -DDDR_BIST_EN
endif
ifeq ($(AX637_PRODUCT), TRUE)
CPPFLAGS += -DAX637_DDR_CONFIG_3733
CPPFLAGS += -DAX637_DDR_PINSWAP
endif
ifneq (,$(filter $(PLATFORM),ax637r_demo_only_emmc ax637r_demo_only_nand))
    CPPFLAGS += -DAX637_DDR_CONFIG_3733
endif
ifeq (,$(findstring $(PLATFORM), "demo_xfv_b01" "demo_xfv_b02" "demo_xfv_a01" "demo_xfv_a02" "demo_xpilot_a03" "demo_xfv_a04" "demo_xfv_m01" "demo_xfv_m02" "demo_xfv_g01" "demo_xfv_j02" "demo_xpilot_j03" "demo_xfv_v02" "demo_xpilot_t01"))
ifeq ($(SUPPORT_AX_DIAG), TRUE)
CPPFLAGS += -DDDRMC_INLINE_ECC_EN
endif
endif
ifneq (,$(filter $(PLATFORM),demo_xfv_j02 demo_xfv_m02 demo_xfv_b01 demo_xfv_v02 demo_dmos_l01 demo_only_nand_ddr512m))
    CPPFLAGS += -DAXM57_DDR_CONFIG_3733
endif
ifeq ($(DDR_TYPE_LPDDR4), TRUE)
CPPFLAGS += -DDRAM_TYPE_LPDDR4
endif
ifneq (,$(strip $(DDR_CFG_TYPE)))
CPPFLAGS +=-DDRAM_CFG_TYPE=$(DDR_CFG_TYPE)
endif
ifeq ($(DDR_WR_CLKWR_SHIFT_EN), TRUE)
CPPFLAGS += -DDDR_WR_CLKWR_SHIFT
endif
ifeq ($(DDR_WDQS_EN), TRUE)
CPPFLAGS += -DDDR_WDQS
endif
ifeq ($(DDR_DETECT_BY_BOARD_ID_EN), TRUE)
CPPFLAGS += -DDDR_DETECT_BOARD_ID
ifeq ($(DDR_FORCE_FIXED_BOARD_ID_EN), TRUE)
CPPFLAGS += -DDDR_FORCE_FIXED_BOARD_ID
endif
endif
ifneq (,$(strip $(SYSTEM_MEMORY_SZ)))
CPPFLAGS +=-DSYSTEM_MEMORY_SZ=$(SYSTEM_MEMORY_SZ)ULL
endif
CPPFLAGS += -I $(DRIVER_PATH)/ddr/ddr
CPPFLAGS += -Wno-error=unused-but-set-variable -Wno-error=maybe-uninitialized -Wno-error=pointer-to-int-cast -Wno-error=int-to-pointer-cast
endif
