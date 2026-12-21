#ifndef __CONFIG_CV_DEMO_H
#define __CONFIG_CV_DEMO_H


/************************* Config: boot **************************/
#define CONFIG_ROM_BASE             0xffff0000
#define CONFIG_ROM_MAX_SIZE         0x10000

#define CONFIG_CORE0_SPL_TEXT_BASE        0x220600
#define CONFIG_CORE0_SPL_MAX_SIZE         0xb0000

#define CONFIG_CORE0_SPL_BSS_START_ADDR   0x2d8000
#define CONFIG_CORE0_SPL_BSS_MAX_SIZE     0x18000

#define CONFIG_CORE1_SPL_TEXT_BASE        0x300000
#define CONFIG_CORE1_SPL_MAX_SIZE         0xe0000

#define CONFIG_CORE1_SPL_BSS_START_ADDR   0x3e8000
#define CONFIG_CORE1_SPL_BSS_MAX_SIZE     0x18000


/************************* Config: mpu/cache **************************/
#define ENABLE_GLOBAL_ICACHE               0
#define ENABLE_GLOBAL_DCACHE               0

#define ENABLE_CACHEABLE_FOR_SAFETY_OCM    0
#define ENABLE_CACHEABLE_FOR_SAFETY_IRAM   0
#define ENABLE_CACHEABLE_FOR_NPU_OCM       0
#define ENABLE_CACHEABLE_FOR_REMAP_DDR     0


/************************* Config: basic driver **************************/
#define CONFIG_SUPPORT_INTERRUPT

#define UART_BAUDATE      115200
#define SAFE_SER_CLK      200000000  /*For UART MAX Baud*/
#define UART_BASE_CLK     SAFE_SER_CLK

#define DELAY_USE_TIMER
#define DELAY_TMR32       5

#define SYSTICK_TMR32     4
#define SYSTICK_HZ        1 //1000



/************************* Config: xxx **************************/



#endif /* __CONFIG_CV_DEMO_H */
