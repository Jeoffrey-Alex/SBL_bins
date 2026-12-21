#include "mmc.h"
#include "errno.h"
#include "cmn.h"
//#include "secure.h"        //mark done: comment this line to ensure compilation
#include "sdhci_cdns.h"
#include "timer.h"
#include "chip_reg.h"
//#include "config.h"        //mark done: comment this line to ensure compilation
#include "boot.h"
#include "board.h"
#include "trace.h"
#include "printf.h"

u8 emmc_dual_boot_initialized = 0;
u8 emmc_dual_boot_read_header = 0;
extern u8 part_switch_time;

#define UDA_PARTITION	0
#define BOOT1_PARTITION	1
#define BOOT2_PARTITION	2

static u8 part_config = 0;
static u8 emmc_config_setted = 0;

static inline void ax_mem_set(void *start, u8 value, int len)
{
	u8 *begin = (u8 *)start;
	while (len--) {
		*begin++ = value;
	}
}

static int get_emmc_partion_config(void *host)
{
	int ret;
	struct mmc_cmd cmd;
	struct mmc_data data;
	int mmc_cmd_len = sizeof(struct mmc_cmd);
	char ext_csd[EXT_CSD_LEN];

	/* Get the Card Status Register */
	ax_mem_set(&cmd, 0, mmc_cmd_len);
	cmd.cmdidx = MMC_CMD_SEND_EXT_CSD;
	cmd.resp_type = MMC_RSP_R1;
	cmd.cmdarg = 0;
	data.dest = ext_csd;
	data.blocks = 1;
	data.blocksize = MMC_MAX_BLOCK_LEN;
	data.flags = MMC_DATA_READ;
	ret = sdhci_send_cmd(host, &cmd, &data);
	if (ret) {
		return -EEMMC_EXT_CSD;
	}

	part_switch_time = ext_csd[EXT_CSD_PART_SWITCH_TIME];
	part_config = ext_csd[EXT_CSD_PART_CONF];

	return 0;
}


/* Modify EXT_CSD[179] which is PARTITION_CONFIG (formerly BOOT_CONFIG)
* based on the passed in values for BOOT_ACK, BOOT_PARTITION_ENABLE and
* PARTITION_ACCESS.
*
* Returns 0 on success.
*/
static int mmc_set_part_conf(void *host, u8 ack, u8 part_num, u8 access)
{
	int ret = 0;
	u8 part_conf;

	part_conf = EXT_CSD_BOOT_ACK(ack) |
		    EXT_CSD_BOOT_PART_NUM(part_num) |
		    EXT_CSD_PARTITION_ACCESS(access);

	ret = mmc_switch(host, EXT_CSD_CMD_SET_NORMAL, EXT_CSD_PART_CONF,
			 part_conf);
	if (ret)
		return ret;

	return ret;
}

int emmc_dual_boot_init(u32 flash_type, u32 clk, u32 bus_width, u32 read_cnt)
{
	int ret = 0;
	trace(EMMC_DUAL_BOOT, EMMC_DUAL_BOOT_START);
	if (!emmc_dual_boot_initialized && (get_slot() == 0) && (emmc_dual_boot_read_header == 1)) {
		ret = emmc_boot_init(flash_type, clk, bus_width, read_cnt);
		if (ret) {
			trace(EMMC_DUAL_BOOT, EMMC_DUAL_ALT_BOOT_FAIL);
			goto emmc_init;
		}
		trace(EMMC_DUAL_BOOT, EMMC_DUAL_ALT_BOOT_COMPLETE);
		emmc_dual_boot_initialized = 1;
		return ret;
	}

emmc_init:
	emmc_dual_boot_initialized = 0;
	trace(EMMC_DUAL_BOOT, EMMC_DUAL_CMD_BOOT_START);
	if (emmc_dual_boot_read_header) {
		clk = 10000000;
		bus_width = BUS_WIDTH_1;
		trace(EMMC_DUAL_BOOT, EMMC_DUAL_CMD_BOOT_READ_HEADER);
	}

	ret = emmc_init(clk, bus_width);
	if (ret < 0) {
		trace(EMMC_DUAL_BOOT, EMMC_DUAL_CMD_BOOT_EMMC_INIT_FAIL);
		return ret;
	}
	if (!emmc_config_setted) {
		void *host = (void *)(EMMC_BASE + SRS_BASE_OFFSET);
		trace(EMMC_DUAL_BOOT, EMMC_DUAL_CMD_BOOT_GET_EMMC_PART_CONF);
		ret = get_emmc_partion_config(host);
		if (ret < 0) {
			trace(EMMC_DUAL_BOOT, EMMC_DUAL_CMD_BOOT_GET_EMMC_PART_CONF_FAIL);
			return ret;
		}
		if (get_slot()) { //1: slotb
			trace(EMMC_DUAL_BOOT, EMMC_DUAL_CMD_BOOT_SET_BOOT2_PART);
			ret = mmc_set_part_conf(host, (part_config >> 6 & 0x1), (part_config >> 3 & 0x7), BOOT2_PARTITION);
		} else { //0:slota
			trace(EMMC_DUAL_BOOT, EMMC_DUAL_CMD_BOOT_SET_BOOT1_PART);
			ret = mmc_set_part_conf(host, (part_config >> 6 & 0x1), (part_config >> 3 & 0x7), BOOT1_PARTITION);
		}
		if (ret) {
			trace(EMMC_DUAL_BOOT, EMMC_DUAL_CMD_BOOT_SET_BOOT_PART_FAIL);
			return ret;
		}
		emmc_config_setted = 1;
	}
	trace(EMMC_DUAL_BOOT, EMMC_DUAL_CMD_BOOT_INIT_FINISH);
	return ret;
}
