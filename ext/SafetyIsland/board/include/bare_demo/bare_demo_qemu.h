#ifndef __CONFIG_BARE_DEMO_QEMU_H
#define __CONFIG_BARE_DEMO_QEMU_H


/************************* Config: boot **************************/
#define CONFIG_ROM_BASE             0xffff0000
#define CONFIG_ROM_MAX_SIZE         0x10000

#define CONFIG_CORE0_SPL_TEXT_BASE        0x220600
#define CONFIG_CORE0_SPL_MAX_SIZE         0xc0000

#define CONFIG_CORE0_SPL_BSS_START_ADDR   0x2e8000
#define CONFIG_CORE0_SPL_BSS_MAX_SIZE     0x8000

#define CONFIG_SYS_MALLOC_SIZE            0X10000

/************************* Config: basic driver **************************/
#define CONFIG_SUPPORT_INTERRUPT

#define UART_BAUDATE      115200

//#define DELAY_USE_TIMER
#define DELAY_TMR32       4

#define SYSTICK_TMR32     5
#define SYSTICK_HZ        1000


/************************* Config: xxx **************************/



#endif /* __CONFIG_BARE_DEMO_QEMU_H */
