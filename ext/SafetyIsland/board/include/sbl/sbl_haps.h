#ifndef __CONFIG_SBL_HAPS_H
#define __CONFIG_SBL_HAPS_H


/************************* Config: boot **************************/
#define CONFIG_ROM_BASE             0xffff0000
#define CONFIG_ROM_MAX_SIZE         0x10000

#define CONFIG_CORE0_SPL_TEXT_BASE        0x200600
#define CONFIG_CORE0_SPL_MAX_SIZE          0x13000

#define CONFIG_CORE0_SPL_BSS_START_ADDR   0x214600
#define CONFIG_CORE0_SPL_BSS_MAX_SIZE       0x2200

#define CONFIG_BOOT_CORE1_VECT_ENTRY_ADDR 0x220600
#define CONFIG_BOOT_CORE1_VECT_TABLE_SIZE       64



/************************* Config: mpu/cache **************************/
#define ENABLE_GLOBAL_ICACHE               0
#define ENABLE_GLOBAL_DCACHE               0

#define ENABLE_CACHEABLE_FOR_SAFETY_OCM    0
#define ENABLE_CACHEABLE_FOR_SAFETY_IRAM   0
#define ENABLE_CACHEABLE_FOR_NPU_OCM       0
#define ENABLE_CACHEABLE_FOR_REMAP_DDR     0



/************************* Config: basic driver **************************/
//#define CONFIG_SUPPORT_INTERRUPT

/* FDL1 download init baudrate must flow ROM(38400 on HAPS platform) */
#define UART_BAUDATE      38400

#define DELAY_USE_TIMER
#define DELAY_TMR32       4

#define SYSTICK_TMR32     5
#define SYSTICK_HZ        1 //1000

/*** Axera WDT ***/
#define WWDT_BASE                       WWDT4_BASE

/*** Axera Spi ***/
#define SPI_BASE                        SPI1_BASE

/************************* Config: Storage partition layout **************************/
#define CONFIG_PARTITION_FROM_STORAGE   0
#define CONFIG_PARTITION_FROM_BUILD     1

/* SBL slot size and emmc gpt size is determined by ROM  */
#define SLOT_SIZE_NOR_SBL               (128*1024)
#define SLOT_SIZE_NAND_SBL              (768*1024)
#define SLOT_SIZE_HYPER_SBL             (256*1024)
#define SLOT_SIZE_EMMC_SBL              (128*1024)
#define EMMC_GPT_SIZE                   (0x100000) /* 1M */

/* metadata size/base addr/offset is fixed  */
#define SLOT_SIZE_NOR_METADATA          (128*1024)
#define SLOT_SIZE_NAND_METADATA         (768*1024)
#define SLOT_SIZE_HYPER_METADATA        (256*1024)
#define SLOT_SIZE_EMMC_METADATA         (128*1024)

#define FLASH_BASE_ADDR_NOR_METADATA    (0x0 + 4*SLOT_SIZE_NOR_SBL)
#define FLASH_BASE_ADDR_NAND_METADATA   (0x0 + 2*SLOT_SIZE_NAND_SBL)
#define FLASH_BASE_ADDR_HYPER_METADATA  (0x0 + 4*SLOT_SIZE_HYPER_SBL)
#define FLASH_BASE_ADDR_EMMC_METADATA   (EMMC_GPT_SIZE + 4*SLOT_SIZE_EMMC_SBL)

#define METADATA_OFFSET_MTDPARTS         (0x0)
#define METADATA_OFFSET_ANTIROLLBACK     (1*1024)
#define METADATA_OFFSET_SECUREDEBUG      (2*1024)

/* SPL/RTOS slot size and flash base addr is determined by config  */
#if CONFIG_PARTITION_FROM_STORAGE == 0

#if CONFIG_PARTITION_FROM_BUILD
#define SLOT_SIZE_NOR_SPL               CONFIG_SIZE_PARTITION_SPL
#define SLOT_SIZE_NAND_SPL              CONFIG_SIZE_PARTITION_SPL
#define SLOT_SIZE_HYPER_SPL             CONFIG_SIZE_PARTITION_SPL
#define SLOT_SIZE_EMMC_SPL              CONFIG_SIZE_PARTITION_SPL

#define SLOT_SIZE_NOR_AUTOSAR           CONFIG_SIZE_PARTITION_RTOS
#define SLOT_SIZE_NAND_AUTOSAR          CONFIG_SIZE_PARTITION_RTOS
#define SLOT_SIZE_HYPER_AUTOSAR         CONFIG_SIZE_PARTITION_RTOS
#define SLOT_SIZE_EMMC_AUTOSAR          CONFIG_SIZE_PARTITION_RTOS

#else
#define SLOT_SIZE_NOR_SPL               (512*1024)
#define SLOT_SIZE_NOR_AUTOSAR           (2*1024*1024)

#define SLOT_SIZE_NAND_SPL              (1*1024*1024)
#define SLOT_SIZE_NAND_AUTOSAR          (4*1024*1024)

#define SLOT_SIZE_HYPER_SPL             (512*1024)
#define SLOT_SIZE_HYPER_AUTOSAR         (2*1024*1024)

#define SLOT_SIZE_EMMC_SPL              (512*1024)
#define SLOT_SIZE_EMMC_AUTOSAR          (2*1024*1024)
#endif

#define FLASH_BASE_ADDR_NOR_SPL         (FLASH_BASE_ADDR_NOR_METADATA + 2*SLOT_SIZE_NOR_METADATA)
#define FLASH_BASE_ADDR_NOR_AUTOSAR     (FLASH_BASE_ADDR_NOR_SPL + 2*SLOT_SIZE_NOR_SPL)

#define FLASH_BASE_ADDR_NAND_SPL        (FLASH_BASE_ADDR_NAND_METADATA + 2*SLOT_SIZE_NAND_METADATA)
#define FLASH_BASE_ADDR_NAND_AUTOSAR    (FLASH_BASE_ADDR_NAND_SPL + 2*SLOT_SIZE_NAND_SPL)

#define FLASH_BASE_ADDR_HYPER_SPL       (FLASH_BASE_ADDR_HYPER_METADATA + 2*SLOT_SIZE_HYPER_METADATA)
#define FLASH_BASE_ADDR_HYPER_AUTOSAR   (FLASH_BASE_ADDR_HYPER_SPL + 2*SLOT_SIZE_HYPER_SPL)

#define FLASH_BASE_ADDR_EMMC_SPL        (FLASH_BASE_ADDR_EMMC_METADATA + 2*SLOT_SIZE_EMMC_METADATA)
#define FLASH_BASE_ADDR_EMMC_AUTOSAR    (FLASH_BASE_ADDR_EMMC_SPL + 2*SLOT_SIZE_EMMC_SPL)
#endif


/************************* Config: Boot manage ******************/
#define CONFIG_BOOT_RTOS   0

#define CONFIG_BOOT_LOG_REDIRECT_TO_BUF   1

#define CONFIG_BOOT_ERROR_ALARM_ENABLE    0
#define CONFIG_BOOT_ERROR_ALARM_TO_IO     1
#define CONFIG_BOOT_ERROR_ALARM_TO_SPI    0

#define CONFIG_BOOT_BIST_CHECK            0
#define CONFIG_BOOT_FUSA_ENABLE                        0
#define CONFIG_BOOT_FUSA_LOCKSTEP_SELFTEST             0
#define CONFIG_BOOT_FUSA_LOCKSTEP_SELFTEST_FAIL_REBOOT 0

/* Notice: Rcore's remap ddr addr/size need to align to Acore's DDR memory layout */
#define CONFIG_REMAP_DDR_ADDR_CORE0       0x106000000
#define CONFIG_REMAP_DDR_SIZE_CORE0       0x100000
#define CONFIG_REMAP_DDR_ADDR_CORE1       0x106100000
#define CONFIG_REMAP_DDR_SIZE_CORE1       0x100000


/************************* Config: xxx **************************/



#endif /* __CONFIG_SBL_HAPS_H */
