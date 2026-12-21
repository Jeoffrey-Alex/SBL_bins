#ifndef OTA_H
#define OTA_H

#include "m57_chip_reg.h"


/**
* bit0: 0 slota. 1 slotb
* bit1: boot stat, set 1,when wdt en, set 0 when boot successful in sbl
* bit[2-3]: 1: last boot stat boot fail, switch slot
* bit[24-30]: save last abort info
* bit31: 0 r5f ota fail. 1 success
*/
enum {
	SLOT = 0,
	BOOT_STAT,
	BOOT_ERR_TIMES,
	DUMMY_BOOT_ERR_TIMES,
	ABORT_INFO=24,
	R5F_SUCCESS=31,
};

static inline void set_swdate_info(u32 val, u32 shift, u32 mask)
{
    writel(mask << shift, SW_DATA0_CLR);
    if (val)
	writel(val << shift, SW_DATA0_SET);
}

static inline void set_r5f_stat(u32 val)
{
	set_swdate_info(!!val, R5F_SUCCESS, 1);
}

#endif /* #ifndef OTA_H */
