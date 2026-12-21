# SPDX-License-Identifier: GPL-2.0
#
# Copyright (C) 2021-2025 Axera Technology (Shanghai) Co., Ltd.
# All rights reserved.
#
# Configuration Makefile for Axera demo_nor_nand platform
# This file defines various build options and settings.
# Modify these settings as needed for your specific build requirements.


# BUILD_DEBUG: Debug build flag (TRUE/FALSE)
# Set to TRUE to enable debug output of the entire build process,
# useful for troubleshooting build script issues.
BUILD_DEBUG          := FALSE

# BUILD_SAFETY_DEBUG: Debug Safety(sbl/rtos) build flag (TRUE/FALSE)
# Set to TRUE to adjust a portion of OCM from rtos to sbl for debug, useful for ddr debug scene
BUILD_SAFETY_DEBUG   := FALSE

# AB support flag
# Set to TRUE to enable all AB partition support.
SUPPORT_AB            := TRUE

# Set to TRUE(when SUPPORT_AB is FALSE) to enable only safety AB(safety is AB, main is non-AB) partition support.
SUPPORT_ONLY_SAFETY_AB := FALSE

UBOOT_DEFCONFIG      := m57-demo-nor-nand_defconfig
LINUX_DEFCONFIG      := m57-tiny_defconfig
LINUX_DTB            := m57-demo-nor-nand.dtb
BUILDROOT_DEFCONFIG  := m57_defconfig
ifeq ($(SUPPORT_AB),TRUE)
PARTITIONS_JSON      := partitions.json
else ifeq ($(SUPPORT_ONLY_SAFETY_AB), TRUE)
PARTITIONS_JSON      := partitions_only_safety_ab.json
else
PARTITIONS_JSON      := partitions_without_ab.json
endif

# SYSTEM_MEMORY_SZ: Memory size for the system (kernel + cmm).
# This is used to determine how much memory is available for the system.
SYSTEM_MEMORY_SZ     := 0x40000000

# LINUX_MEMORY_SZ: Memory size for the Linux kernel.
# This is used to determine how much memory is available for the Linux kernel.
LINUX_MEMORY_SZ      := 0x18000000

ifneq ($(findstring yes, $(asan) $(kdebug)),)
PARTITIONS_JSON      := partitions_asan.json
SYSTEM_MEMORY_SZ     := 0x100000000
LINUX_MEMORY_SZ      := 0x80000000
endif

# SUPPORT_FASTBOOT: Enable fast boot optimization (TRUE/FALSE)
# Set to TRUE to enable mechanisms that accelerate system boot time.
SUPPORT_FASTBOOT      := FALSE

# Enable or disable Axera GZIP decompression support (TRUE/FALSE)
SUPPORT_GZIPD         := TRUE

# Type of flash memory for SBL (e.g., NOR, W35N, NAND_2K)
SBL_FLASH             := NOR

# Type/para of main nand flash for input to SBL nand flash driver on the dual-medium scenario
# Possible values: 2K/4K/2KMP/4KMP
SBL_MAIN_NAND_FLASH_TYPE   := 4K
# Possible values: 0~127
SBL_MAIN_NAND_FLASH_SAMPLE_DELAY  := 3

# DDR_INIT_ON_SPL: Flag to indicate DDR initialization in Acore SPL or Rcore SBL
# Possible values: TRUE, FALSE
DDR_INIT_ON_SPL       := FALSE

# DDR_DETECT_BY_BOARD_ID_EN: Flag to enable match DDR parameters by board ID in the DDR driver.
# Possible values: TRUE, FALSE
DDR_DETECT_BY_BOARD_ID_EN    := TRUE

# DDR_FORCE_FIXED_BOARD_ID_EN: Flag to enable use fixed board ID to match DDR parameters in the DDR driver.
# Valid only when DDR_DETECT_BY_BOARD_ID_EN is TRUE.
# Possible values: TRUE, FALSE
DDR_FORCE_FIXED_BOARD_ID_EN  := FALSE

# ROOTFS_ON_NAND: Flag to indicate whether the root filesystem is stored on NAND flash.
# Possible values: TRUE, FALSE
ROOTFS_ON_NAND        := TRUE

# ROOTFS_NAND_TYPE: Specifies the type of NAND flash used for the root filesystem
# when ROOTFS_ON_NAND is TRUE.
# Possible values: W35N, NAND_2K, etc.
ROOTFS_NAND_TYPE      := W35N04JW

# ROOTFS_FS_TYPE: Rootfs filesystem type
# Possible values: UBI, EXT4, SQUASH, etc.
ROOTFS_FS_TYPE        := UBI

#
# The following are information security configuration options.
#

# SUPPORT_ATF: Flag to indicate whether ARM Trusted Firmware (ATF) support is enabled.
# Possible values: TRUE, FALSE
SUPPORT_ATF           := TRUE

# SUPPORT_CPU_FORCE_SLEEP: Enable CPU force sleep support in ATF (TRUE/FALSE)
SUPPORT_CPU_FORCE_SLEEP := FALSE

# SUPPORT_OPTEE: Flag to indicate whether OP-TEE support is enabled.
# Possible values: TRUE, FALSE
SUPPORT_OPTEE         := TRUE

# SECURE_BOOT: Secure boot flag (TRUE/FALSE)
# Set to TRUE to compile and build secure boot images and package them.
SECURE_BOOT           := FALSE

# ENABLE_CIPHER: Flag to indicate whether cipher support is enabled.
# Setting it to TRUE enables the cipher, while setting it to FALSE disables it.
ENABLE_CIPHER         := FALSE

# SIGN_USE_RSA3072: Use RSA3072 key for signing (TRUE/FALSE)
# Set to TRUE to use RSA3072 key for signing images, otherwise RSA2048 key will be used.
SIGN_USE_RSA3072      := FALSE

# ROOTFS_DMVERITY: rootfs dm-verity flag (TRUE/FALSE)
# Set to TRUE to compile and build secure boot rootfs images and package them.
ROOTFS_DMVERITY       := FALSE

# SECURE_DEBUG: Support secure debug flag (TRUE/FALSE)
# Set to TRUE to enable secure debug in boot.
SECURE_DEBUG          := FALSE

# ENABLE_ANTIROLLBACK: Enable anti-rollback feature (TRUE/FALSE)
# Set to TRUE to enable anti-rollback feature.
ENABLE_ANTIROLLBACK   := FALSE

# Enable or disable Selinux support (TRUE/FALSE)
ENABLE_SELINUX        := FALSE

# Enable or disable Cryptsetup support (TRUE/FALSE)
# Set to TRUE to enable FDE.
SUPPORT_CRYPTSETUP    := FALSE

# Enable or disable Ecryptfs support (TRUE/FALSE)
# Set to TRUE to enable AXsyslog cipher.
SUPPORT_ECRYPTFS      := FALSE

#
# The following variables are defined but not currently used:
#

# ATF_IMG_LOAD_ADDR: Load address for the ARM Trusted Firmware (ATF) image.
ATF_IMG_LOAD_ADDR    := 0x100104000

# OPTEE_IMG_LOAD_ADDR: Load address for the OP-TEE image.
OPTEE_IMG_LOAD_ADDR  := 0x104000000

# UBOOT_IMG_LOAD_ADDR: Load address for the U-Boot bootloader image.
UBOOT_IMG_LOAD_ADDR  := 0x100200000

#
# Validation checks for configuration options
#

# Check if the flags are set to either TRUE or FALSE
check_flag = $(if $(filter TRUE FALSE,$($(1))),,$(error $(1) must be either TRUE or FALSE))

# Check if a variable is a valid hexadecimal number
is_hex = $(shell echo "$($(1))" | grep -q -E '^0x[0-9a-fA-F]+$$' && echo TRUE)
check_hex = $(if $(strip $($(1))),$(if $(filter TRUE,$(call is_hex,$(1))),,$(error $(1) must be a hexadecimal number.)),)

# Check if a dependent variable is defined AND not empty when a controlling variable has a specific value
# Usage: $(call check_dependency,DEPENDENT_VAR,CONTROLLING_VAR,REQUIRED_VALUE)
check_dependency = $(if $(filter $(3),$($(2))), \
                      $(if $(filter undefined,$(origin $(1))), \
                        $(error $(1) must be defined when $(2) is $(3)), \
                        $(if $(strip $($(1))),, \
                          $(error $(1) must not be empty when $(2) is $(3)) \
                        ) \
                      ), \)

$(call check_flag,BUILD_DEBUG)
$(call check_flag,SECURE_BOOT)
$(call check_flag,ENABLE_CIPHER)
$(call check_flag,SUPPORT_ATF)
$(call check_flag,SUPPORT_CPU_FORCE_SLEEP)
$(call check_flag,SUPPORT_OPTEE)
$(call check_flag,SIGN_USE_RSA3072)
$(call check_flag,SUPPORT_GZIPD)
$(call check_flag,ROOTFS_ON_NAND)
$(call check_flag,SECURE_DEBUG)
$(call check_flag,SUPPORT_FASTBOOT)

$(call check_hex,SYSTEM_MEMORY_SZ)
$(call check_hex,LINUX_MEMORY_SZ)
$(call check_hex,ATF_IMG_LOAD_ADDR)
$(call check_hex,OPTEE_IMG_LOAD_ADDR)
$(call check_hex,UBOOT_IMG_LOAD_ADDR)

# Check if ROOTFS_NAND_TYPE is defined and not empty when ROOTFS_ON_NAND is TRUE
$(call check_dependency,ROOTFS_NAND_TYPE,ROOTFS_ON_NAND,TRUE)

# Check for invalid flag combinations
not_equal = $(if $(filter-out $(2),$($(1))),,$(error $(3)))
check_combination = $(if $(filter $(2),$($(1))),$(call not_equal,$(3),$(4),$(3) cannot be $(4) when $(1) is $(2)))

# Add invalid combinations here
$(call check_combination,SECURE_BOOT,FALSE,ENABLE_CIPHER,TRUE)
$(call check_combination,SECURE_BOOT,FALSE,ROOTFS_DMVERITY,TRUE)
#$(call check_combination,SECURE_BOOT,FALSE,SUPPORT_ATF,TRUE)
#$(call check_combination,SECURE_BOOT,FALSE,SUPPORT_OPTEE,TRUE)
$(call check_combination,ROOTFS_FS_TYPE,UBI,ROOTFS_ON_NAND,FALSE)
$(call check_combination,ROOTFS_FS_TYPE,UBI,ROOTFS_DMVERITY,TRUE)
$(call check_combination,SECURE_BOOT,FALSE,SECURE_DEBUG,TRUE)
$(call check_combination,SECURE_BOOT,FALSE,ENABLE_ANTIROLLBACK,TRUE)
$(call check_combination,ROOTFS_ON_NAND,TRUE,ROOTFS_FS_TYPE,EXT4)
