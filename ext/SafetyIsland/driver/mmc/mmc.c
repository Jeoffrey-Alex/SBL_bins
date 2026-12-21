#include "mmc.h"
#include "errno.h"
#include "cmn.h"
//#include "secure.h"      //mark done: comment this line to ensure compilation
#include "sdhci_cdns.h"
#include "timer.h"
#include "chip_reg.h"
#include "trace.h"
#include "board.h"
#include "printf.h"
#include "boot.h"

//#define EMMC_PART_SWTICH_TEST
//#define EMMC_ADDRESSING_64_SPACE_TEST

static u8 part_switch_time;
static u8 high_capacity = 0;
static u8 sd_version = 1;
//mmc card set rca, but sd get rca
static u16 rca = 1;
static u8 emmc_card_initialized = 0;
static u8 sd_card_initialized = 0;
extern u32 current_bus_width[2];
extern u32 current_clock[2];
u32 emmc_phy_legacy_delayline = 0;//legacy mode
u32 emmc_phy_hs_delayline = 0;    // hs mode
u32 sd_phy_default_delayline = 0; //default mode
static u8 emmc_part_conf = 0;
static u8 ext_csd_ready = 0;

static u32 freqs[] = {400000, 300000, 200000, 100000};

static struct part_map emmc_part_infos[MAX_PARTITION_NUM] = {0};

int mmc_switch(void *host, u8 set, u8 index, u8 value);
static int mmc_send_ext_csd(void *host, char *ext_csd);
int mmc_write_blocks(void *host, u32 start, u32 blkcnt, const void *src);
int mmc_send_status(void *host, unsigned int *status);

static inline void mem_set(void *start, u8 value, int len)
{
	u8 *begin = (u8 *)start;
	while (len--) {
		*begin++ = value;
	}
}

int mmc_set_blocklen(void *host, int len)
{
	struct mmc_cmd cmd;
	int ret = 0;
	int mmc_cmd_len = sizeof(struct mmc_cmd);

	mem_set(&cmd, 0, mmc_cmd_len);
	cmd.cmdidx = MMC_CMD_SET_BLOCKLEN;
	cmd.resp_type = MMC_RSP_R1;
	cmd.cmdarg = len;

	if (sdhci_send_cmd(host, &cmd, NULL))
		ret = -EMMC_SET_BLKLEN;

	return ret;
}

int mmc_switch_part(void *host, unsigned int part_num)
{
	int ret;
	int retry = 3;

	if (ext_csd_ready) {
		if (part_num == (emmc_part_conf & PART_ACCESS_MASK))
			return 0;
	} else {
		u8 emmc_ext_csd[EXT_CSD_LEN] __attribute__((aligned(8)));
		if (mmc_send_ext_csd(host, (char *)emmc_ext_csd)) {
			printf("mmc_send_ext_csd return fail in mmc_switch_part\n");
			return -1;
		} else {
			ext_csd_ready = 1;
			emmc_part_conf = (u8)emmc_ext_csd[EXT_CSD_PART_CONF];
			part_switch_time = (u8)emmc_ext_csd[EXT_CSD_PART_SWITCH_TIME];
		}
	}

	do {
		ret = mmc_switch(host, EXT_CSD_CMD_SET_NORMAL,
				 EXT_CSD_PART_CONF,
				 (emmc_part_conf & ~PART_ACCESS_MASK)
				 | (part_num & PART_ACCESS_MASK));
	} while (ret && retry--);

	if (!ret)
		emmc_part_conf = (emmc_part_conf & ~PART_ACCESS_MASK)
				| (part_num & PART_ACCESS_MASK);

	return ret;
}

int mmc_partconf(unsigned int part_num)
{
	void *sdhci_host = (void *)(EMMC_BASE + SRS_BASE_OFFSET);
	int ret = 0;

	ret = mmc_switch_part(sdhci_host, part_num);
	if(ret) {
		printf("mmc_switch_part failed: ret %d, part_num %d\n", ret, part_num);
	}

	return ret;
}

int emmc_read(char *dest, u32 start_addr, int size)
{
	void *sdhci_host = (void *)(EMMC_BASE + SRS_BASE_OFFSET);
	int ret;
	u32 start_blk, blk_cnt;

	if (start_addr % MMC_MAX_BLOCK_LEN) {
		//printf("emmc_read input param is not aligned\n");
		return -1;
	}

	start_blk = start_addr / MMC_MAX_BLOCK_LEN;
	blk_cnt = (size + MMC_MAX_BLOCK_LEN - 1) / MMC_MAX_BLOCK_LEN;
	ret = mmc_read_blocks(sdhci_host, (void *)dest, start_blk, blk_cnt);

	return ret;
}

int emmc_write(char *src, u32 start_addr, int size)
{
	void *sdhci_host = (void *)(EMMC_BASE + SRS_BASE_OFFSET);
	int ret;
	u32 start_blk, blk_cnt;

	if ((start_addr % MMC_MAX_BLOCK_LEN) || (size % MMC_MAX_BLOCK_LEN)) {
		//printf("emmc_write input param is not aligned\n");
		return -1;
	}

	start_blk = start_addr / MMC_MAX_BLOCK_LEN;
	blk_cnt = (size + MMC_MAX_BLOCK_LEN - 1) / MMC_MAX_BLOCK_LEN;
	ret = mmc_write_blocks(sdhci_host, start_blk, blk_cnt, (const void *)src);

	return ret;
}

int sd_read(char *dest, u32 start_addr, int size)
{
	void *sdhci_host = (void *)(SD_MST1_BASE + SRS_BASE_OFFSET);
	int ret;
	u32 start_blk, blk_cnt;

	if (start_addr % MMC_MAX_BLOCK_LEN) {
		//printf("emmc_read input param is not aligned\n");
		return -1;
	}

	start_blk = start_addr / MMC_MAX_BLOCK_LEN;
	blk_cnt = (size + MMC_MAX_BLOCK_LEN - 1) / MMC_MAX_BLOCK_LEN;
	ret = mmc_read_blocks(sdhci_host, (void *)dest, start_blk, blk_cnt);

	return ret;
}

int mmc_read_blocks(void *host, void *dst, u32 start, u32 blkcnt)
{
	struct mmc_cmd cmd;
	struct mmc_data data;
	int mmc_cmd_len = sizeof(struct mmc_cmd);

	mem_set(&cmd, 0, mmc_cmd_len);
	if (blkcnt > 1)
		cmd.cmdidx = MMC_CMD_READ_MULTIPLE_BLOCK;
	else
		cmd.cmdidx = MMC_CMD_READ_SINGLE_BLOCK;

	//check high capacity
	if (high_capacity)
		cmd.cmdarg = start;
	else
		cmd.cmdarg = start * MMC_MAX_BLOCK_LEN;

	cmd.resp_type = MMC_RSP_R1;

	data.dest = dst;
	data.blocks = blkcnt;
	data.blocksize = MMC_MAX_BLOCK_LEN;
	data.flags = MMC_DATA_READ;

	if (sdhci_send_cmd(host, &cmd, &data))
		return -EMMC_READ_BLK;

	if (blkcnt > 1) {
		mem_set(&cmd, 0, mmc_cmd_len);
		cmd.cmdidx = MMC_CMD_STOP_TRANSMISSION;
		cmd.cmdarg = 0;
		cmd.resp_type = MMC_RSP_R1b;
		if (sdhci_send_cmd(host, &cmd, NULL)) {
			return -EMMC_RSTOP_TRANS;
		}
	}

	return 0;
}

static int mmc_poll_for_busy(void *host, int timeout_ms)
{
	unsigned int status;
	int err;

	while (1) {
		err = mmc_send_status(host, &status);
		if (err)
			return err;

		if ((status & MMC_STATUS_RDY_FOR_DATA) &&
		    (status & MMC_STATUS_CURR_STATE) !=
		     MMC_STATE_PRG)
			break;

		if (status & MMC_STATUS_MASK) {
			printf("Status Error: 0x%x\n", status);
			return -1;
		}

		if (timeout_ms-- <= 0)
			break;

		udelay(1000);
	}

	if (timeout_ms <= 0) {
		printf("Timeout waiting card ready\n");
		return -1;
	}

	return 0;
}


int mmc_write_blocks(void *host, u32 start, u32 blkcnt, const void *src)
{
	struct mmc_cmd cmd;
	struct mmc_data data;
	int mmc_cmd_len = sizeof(struct mmc_cmd);
	int timeout_ms = 1000;

	mem_set(&cmd, 0, mmc_cmd_len);
	if (blkcnt == 1)
		cmd.cmdidx = MMC_CMD_WRITE_SINGLE_BLOCK;
	else
		cmd.cmdidx = MMC_CMD_WRITE_MULTIPLE_BLOCK;

	//check high capacity
	if (1)
		cmd.cmdarg = start;
	else
		cmd.cmdarg = start * MMC_MAX_BLOCK_LEN;

	cmd.resp_type = MMC_RSP_R1;

	data.src = src;
	data.blocks = blkcnt;
	data.blocksize = MMC_MAX_BLOCK_LEN;
	data.flags = MMC_DATA_WRITE;

	if (sdhci_send_cmd(host, &cmd, &data)) {
		return -1;
	}

	if (blkcnt > 1) {
		cmd.cmdidx = MMC_CMD_STOP_TRANSMISSION;
		cmd.cmdarg = 0;
		cmd.resp_type = MMC_RSP_R1b;
		if (sdhci_send_cmd(host, &cmd, NULL)) {
			return -EMMC_WSTOP_TRANS;
		}
	}

	if (mmc_poll_for_busy(host, timeout_ms))
		return -1;

	return 0;
}

int mmc_send_status(void *host, unsigned int *status)
{
	struct mmc_cmd cmd;
	int err, retries = 5;
	int mmc_cmd_len = sizeof(struct mmc_cmd);

	mem_set(&cmd, 0, mmc_cmd_len);
	cmd.cmdidx = MMC_CMD_SEND_STATUS;
	cmd.resp_type = MMC_RSP_R1;
	cmd.cmdarg = rca << 16;

	while (retries--) {
		err = sdhci_send_cmd(host, &cmd, NULL);
		if (!err) {
			*status = cmd.response[0];
			return 0;
		}
	}
	return -EMMC_GET_STATUS;
}

int mmc_switch(void *host, u8 set, u8 index, u8 value)
{
	unsigned int status;
	struct mmc_cmd cmd;
	int timeout_ms = DEFAULT_CMD6_TIMEOUT_MS;
	int is_part_switch = (set == EXT_CSD_CMD_SET_NORMAL) &&
				  (index == EXT_CSD_PART_CONF);
	int retries = 3;
	int ret;
	int mmc_cmd_len = sizeof(struct mmc_cmd);

	if (is_part_switch && part_switch_time)
		timeout_ms = part_switch_time * 10;

	mem_set(&cmd, 0, mmc_cmd_len);
	cmd.cmdidx = MMC_CMD_SWITCH;
	cmd.resp_type = MMC_RSP_R1b;
	cmd.cmdarg = (MMC_SWITCH_MODE_WRITE_BYTE << 24) |
				 (index << 16) |
				 (value << 8);

	do {
		ret = sdhci_send_cmd(host, &cmd, NULL);
	} while (ret && retries-- > 0);

	if (ret)
		return -EEMMC_CMD_SWITCH;

	//calculate retries accroding to timeout_ms
	retries = timeout_ms * 1000 / 100;
	do {
		ret = mmc_send_status(host, &status);

		if (!ret && (status & MMC_STATUS_SWITCH_ERROR)) {
			return -EEMMC_CMD_SWITCH;
		}
		if (!ret && (status & MMC_STATUS_RDY_FOR_DATA))
			return 0;

		udelay(100);
	} while (retries--);

	return -EEMMC_CMD_SWITCH;
}

static int mmc_send_ext_csd(void *host, char *ext_csd)
{
	struct mmc_cmd cmd;
	struct mmc_data data;
	int ret;
	int mmc_cmd_len = sizeof(struct mmc_cmd);
	mem_set(&cmd, 0, mmc_cmd_len);
	/* Get the Card Status Register */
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

	return ret;
}

static int mmc_select_mode(void *host, enum bus_mode mode)
{
	int ret = 0;
	int speed = 0;
	unsigned int clock;
	char ext_csd[EXT_CSD_LEN];
	/* set mode */
	switch (mode) {
		case MMC_LEGACY:
			speed = EXT_CSD_TIMING_LEGACY;
			clock = LEGACY_EMMC_CLK;
			break;
		case MMC_HS:
			speed = EXT_CSD_TIMING_HS;
			clock = HS_EMMC_CLK;
			break;
		default:
			return -EINVAL; /* Invalid argument */
	}
	/* mmc set card speed */
	ret = mmc_switch(host, EXT_CSD_CMD_SET_NORMAL, EXT_CSD_HS_TIMING, speed);
	if (ret)
		return ret;

	sdhci_set_emmc_bus_mode(host, mode);

	ret = sdhci_set_clock(host, clock, CLK_200M);
	if (ret) {
		//printf("set clock to %d\n fail\n", clk);
		return ret;
	}

	if (mode == MMC_HS) {
		/* Now check to see that it worked */
		ret = mmc_send_ext_csd(host, ext_csd);
		if (ret)
			return ret;

		/* No high-speed support */
		if (!ext_csd[EXT_CSD_HS_TIMING]) {
			sdhci_set_emmc_bus_mode(host, MMC_LEGACY);
			sdhci_set_clock(host, LEGACY_EMMC_CLK, CLK_200M);
			return -ENOTSUPP;	/* Operation is not supported */
		}

	}
	return ret;
}
static int sd_select_bus_width(void *host, int w)
{
	int err;
	struct mmc_cmd cmd;
	int mmc_cmd_len = sizeof(struct mmc_cmd);

	if ((w != 4) && (w != 1))
		return -1;

	mem_set(&cmd, 0, mmc_cmd_len);
	cmd.cmdidx = MMC_CMD_APP_CMD;
	cmd.resp_type = MMC_RSP_R1;
	cmd.cmdarg = rca << 16;

	err = sdhci_send_cmd(host, &cmd, NULL);
	if (err)
		return err;

	mem_set(&cmd, 0, mmc_cmd_len);
	cmd.cmdidx = SD_CMD_APP_SET_BUS_WIDTH;
	cmd.resp_type = MMC_RSP_R1;
	if (w == 4)
		cmd.cmdarg = 2;
	else if (w == 1)
		cmd.cmdarg = 0;
	err = sdhci_send_cmd(host, &cmd, NULL);
	if (err)
		return err;

	return 0;
}

static int emmc_select_bus_width(void *host, int w)
{
	int err;
	u8 ext_bus_width = 0;

	/* emmc default 1 bit */
	if ((w != 1) && (w != 4) && (w != 8))
		return -1;
	if (1 == w) {
		ext_bus_width = 0;
	} else if (4 == w) {
		ext_bus_width = 1;
	} else if (8 == w) {
		ext_bus_width = 2;
	} else {
		//printf("emmc set bus width param error");
		return -1;
	}

	/* configure the bus width (card + host) */
	err = mmc_switch(host, EXT_CSD_CMD_SET_NORMAL, EXT_CSD_BUS_WIDTH,
						ext_bus_width);
	return err;
}

static int mmc_startup(void *host, CARD_TYPE card_type)
{
	int ret = 0;
	u8 mmc_version = 0;
	struct mmc_cmd cmd;
	int mmc_cmd_len = sizeof(struct mmc_cmd);

	/* Put the Card in Identify Mode */
	mem_set(&cmd, 0, mmc_cmd_len);
	cmd.cmdidx = MMC_CMD_ALL_SEND_CID;
	cmd.resp_type = MMC_RSP_R2;
	cmd.cmdarg = 0;
	ret = sdhci_send_cmd(host, &cmd, NULL);
	if (ret) {
		return -EEMMC_CID;
	}

	/* set rsa emmc set rca, but sd get rca */
	mem_set(&cmd, 0, mmc_cmd_len);
	cmd.cmdidx = MMC_CMD_SET_RELATIVE_ADDR;
	if (card_type == CARD_EMMC) {
		cmd.cmdarg = rca << 16;
	} else {
		cmd.cmdarg = 0;
	}
	cmd.resp_type = MMC_RSP_R1;
	ret = sdhci_send_cmd(host, &cmd, NULL);
	if (ret) {
		return -EMMC_SET_RCA;
	}
	if (card_type == CARD_SD)
		rca = (cmd.response[0] >> 16) & 0xFFFF;

	/* Get the Card-Specific Data */
	mem_set(&cmd, 0, mmc_cmd_len);
	cmd.cmdidx = MMC_CMD_SEND_CSD;
	cmd.resp_type = MMC_RSP_R2;
	cmd.cmdarg = rca << 16;
	ret = sdhci_send_cmd(host, &cmd, NULL);
	if (ret) {
		return -EMMC_CSD;
	}
	mmc_version = (cmd.response[0] >> 26) & 0xF;
	/* mmc version low than 4 don't support EXT_CSD*/
	if (card_type == CARD_EMMC && mmc_version < 4)
		return -EEVERSION_L4;

	/* Select the card, and put it into Transfer Mode */
	mem_set(&cmd, 0, mmc_cmd_len);
	cmd.cmdidx = MMC_CMD_SELECT_CARD;
	cmd.resp_type = MMC_RSP_R1;
	cmd.cmdarg = rca << 16;
	ret = sdhci_send_cmd(host, &cmd, NULL);
	if (ret) {
		return -EMMC_SELECT_CARD;
	}

	return 0;
}

static int mmc_send_if_cond(void *host)
{
	struct mmc_cmd cmd;
	int err;
	int mmc_cmd_len = sizeof(struct mmc_cmd);

	mem_set(&cmd, 0, mmc_cmd_len);
	cmd.cmdidx = SD_CMD_SEND_IF_COND;
	/* We set the bit if the host supports voltages between 2.7 and 3.6 V */
	cmd.cmdarg = 0x1aa;
	cmd.resp_type = MMC_RSP_R7;

	err = sdhci_send_cmd(host, &cmd, NULL);

	if (err)
		return err;

	if ((cmd.response[0] & 0xff) != 0xaa)
		return -1;
	else
		sd_version = 2;

	return 0;
}


static int sd_send_op_cond(void *host)
{
	int timeout = 2000000; //2S
	int time = 0;
	int err;
	struct mmc_cmd cmd;
	int mmc_cmd_len = sizeof(struct mmc_cmd);

	/* JEDEC Standard No. 6.4.1 Figure 6-4, timeout value for initialization process = 1Sec end of first ACMD41 to card ready. */
	time = getCurrTime(USEC);
	while (1) {
		mem_set(&cmd, 0, mmc_cmd_len);
		cmd.cmdidx = MMC_CMD_APP_CMD;
		cmd.resp_type = MMC_RSP_R1;
		cmd.cmdarg = 0;

		err = sdhci_send_cmd(host, &cmd, NULL);

		if (err)
			return err;

		mem_set(&cmd, 0, mmc_cmd_len);
		cmd.cmdidx = SD_CMD_APP_SEND_OP_COND;
		cmd.resp_type = MMC_RSP_R3;

		/*
		 * bit15~23 is voltage window
		 * bit15  2.7-2.8V
		 * bit16  2.8-2.9V
		 * ...............
		 * bit20  3.2-3.3V
		 * bit21  3.3-3.4V
		 * bit23  3.5-3.6V
		 */
		//use 3.3V
		cmd.cmdarg = (0x300000 & 0xff8000);

		if (sd_version == 2)
			cmd.cmdarg |= OCR_HCS;

		err = sdhci_send_cmd(host, &cmd, NULL);

		if (err)
			return err;

		if (cmd.response[0] & OCR_BUSY)
			break;

		if (getCurrTime(USEC) - time > timeout)
			return -ESD_OCR_TIMEOUT;

		udelay(10);
	}

	high_capacity = ((cmd.response[0] & OCR_HCS) == OCR_HCS);

	return 0;
}

int sd_init_card(void *host, CARD_TYPE card_type)
{
	int ret;
	struct mmc_cmd cmd;
	int mmc_cmd_len = sizeof(struct mmc_cmd);

	/* set default */
	high_capacity = 0;
	rca = 0;
	udelay(1000); //mc20e after power up need wait stable of power, TBC need delay

	mem_set(&cmd, 0, mmc_cmd_len);
	cmd.cmdarg = 0x0;
	cmd.cmdidx = MMC_CMD_GO_IDLE_STATE;
	cmd.resp_type = MMC_RSP_NONE;
	ret = sdhci_send_cmd(host, &cmd, NULL);
	if (ret)
		return ret;
	udelay(2000);

	/* Test for SD version 2 */
	ret = mmc_send_if_cond(host);
	if (ret)
		return ret;
	/* Now try to get the SD card's operating condition */
	ret = sd_send_op_cond(host);
	if (ret)
		return -EMMC_OCR;

	ret = mmc_startup(host, CARD_SD);

	return ret;
}

int emmc_init_card(void *host, CARD_TYPE card_type)
{
	int ret;
	struct mmc_cmd cmd;
	int mmc_cmd_len = sizeof(struct mmc_cmd);
	int timeout = 2000000; //2S
	int time = 0;
	u32 ocr = 0;
	trace(EMMC, EMMC_CARD_INIT);
	/* set default */
	high_capacity = 0;
	rca = 1;

	mem_set(&cmd, 0, mmc_cmd_len);
	cmd.cmdarg = 0x0;
	cmd.cmdidx = MMC_CMD_GO_IDLE_STATE;
	cmd.resp_type = MMC_RSP_NONE;
	ret = sdhci_send_cmd(host, &cmd, NULL);
	if (ret)
		return ret;
	udelay(1000);//in kernel delay 2ms

	mem_set(&cmd, 0, mmc_cmd_len);
	cmd.cmdarg = 0x0;
	cmd.cmdidx = MMC_CMD_SEND_OP_COND;
	cmd.resp_type = MMC_RSP_R3;
	ret = sdhci_send_cmd(host, &cmd, NULL);
	if (!ret) {
		ocr = cmd.response[0];
	} else {
		return -EMMC_OCR;
	}

	/* emmc not support 1.8V IO */
	if (ocr != 0 && !(ocr & EMMC_IO_1V8)) {
		printf("warning: ocr not suppoer 1.8V\n");
	}

	/* The Device shall complete its initialization within 1 second from the first CMD1 with a valid
	 * OCR range if boot operation is not executed.
	 */
	time = getCurrTime(USEC);
	while (getCurrTime(USEC) - time < timeout) {
		mem_set(&cmd, 0, mmc_cmd_len);
		if (get_emmc_voltage()) {
			cmd.cmdarg = EMMC_HCS | EMMC_IO_1V8 ;
		} else {
			cmd.cmdarg = EMMC_HCS | EMMC_IO_3V3 ;
		}
		cmd.cmdidx = MMC_CMD_SEND_OP_COND;
		cmd.resp_type = MMC_RSP_R3;
		ret = sdhci_send_cmd(host, &cmd, NULL);
		if (ret)
			return ret;
		if (cmd.response[0] & OCR_BUSY)
			break;
		udelay(10);
	}
	if (!(cmd.response[0] & OCR_BUSY)) {
		return -EMMC_OCR;
	}

	if (cmd.response[0] & OCR_HCS)
		high_capacity = 1;

	//mmc send cmd1... to transfer mode
	ret = mmc_startup(host, CARD_EMMC);

	return ret;
}

int emmc_init(u32 clk, u32 bus_width)
{
	int ret = 0;
	int i;
	int restore_fail = 1;
	int clk_cnt = sizeof(freqs) / sizeof(freqs[0]);
	void *sdhci_host = (void *)(EMMC_BASE + SRS_BASE_OFFSET);
	u32 div_reg;
	u32 clk_reg = 0xFFFFFFFF;
	u32 bus_width_reg = 0xFFFFFFFF;
	u8 emmc_ext_csd[EXT_CSD_LEN] __attribute__((aligned(8)));

	if (get_boot_mode(get_chip_mode()) == FLASH_EMMC) {    //for only_emmc_uda boot time optimize
		restore_fail = restore_emmc_host_regs();
		if (!restore_fail) {
			emmc_card_initialized = 1;
			rca = 1;
			/*
			 * Fast restore path skips CMD1/OCR_HCS negotiation.
 			 * Supported eMMC devices on this platform are block-addressed, so keep
 			 * high_capacity set for subsequent block reads.
 			 */
			high_capacity = 1;

			/* get ext_csd if not success, init emmc fully */
			mem_set((void *)emmc_ext_csd, 0, EXT_CSD_LEN);
			if (mmc_send_ext_csd(sdhci_host, (char *)emmc_ext_csd)) {
				restore_fail = 1;
				emmc_card_initialized = 0;
				warn("emmc restore fail, try init fully\n");
			} else {
				ext_csd_ready = 1;
				part_switch_time = (u8)emmc_ext_csd[EXT_CSD_PART_SWITCH_TIME];
				emmc_part_conf = (u8)emmc_ext_csd[EXT_CSD_PART_CONF];

				div_reg = readw((u32)sdhci_host + SDHCI_CLK_CTRL_R);
				bus_width_reg = readb((u32)sdhci_host + SDHCI_HOST_CTRL1_R); ;

				bus_width_reg = (bus_width_reg & SDHCI_CTRL_8BITBUS) ? 8 : ((bus_width_reg & SDHCI_CTRL_4BITBUS) ? 4 : 1);
				div_reg = (((div_reg & 0xE0) >> 6) << 8) | ((div_reg & 0xff00) >> 8);
				clk_reg = CLK_200M / (div_reg ?  (2 * div_reg) : 1);
				if (clk == clk_reg)
					current_clock[current_flash] = clk;
				if (bus_width_reg == bus_width)
					current_bus_width[current_flash] = bus_width;
			}
		}
	}

	trace(EMMC, EMMC_START);
	if(!((get_boot_mode(get_chip_mode()) == FLASH_EMMC) && !restore_fail)) {
		/* set clk source to 200M is default, needn't configure*/

		/* pins config */
		emmc_pins_config();

		for (i = 0; i < clk_cnt; i++) {
			trace(EMMC, EMMC_HOST_INIT);
			ret  = sdhci_host_init(sdhci_host, CARD_EMMC);
			if (ret) {
				printf("host init fail\n");
				continue;
			}

			ret = sdhci_host_start(sdhci_host, CARD_EMMC);
			if (ret) {
				trace(EMMC, EMMC_HOST_INIT_FAIL);
				printf("emmc host start fail\n");
				continue;
			}
			trace(EMMC, EMMC_HOST_INIT_SUCCESS);

			emmc_reset(); //rst

			trace(EMMC, EMMC_SET_INIT_CLK);
			/* enable low than 400Khz to initialize emmc card */
			ret = sdhci_set_clock(sdhci_host, freqs[i], CLK_200M);
			if (ret) {
				trace(EMMC, EMMC_SET_INIT_CLK_FAIL);
				printf("set clock to %d\n fail\n", clk);
				continue;
			}
			trace(EMMC, EMMC_SET_INIT_CLK_SUCCESS);
			udelay(1000);
			trace(EMMC, EMMC_CARD_INIT);
			ret = emmc_init_card(sdhci_host, CARD_EMMC);
			if (ret) {
				trace(EMMC, EMMC_CARD_INIT_FAIL);
				printf("emmc init card fail\n");
				continue;
			}
			trace(EMMC, EMMC_CARD_INIT_SUCCESS);

			/* set block len */
			trace(EMMC, EMMC_SET_BLOCKLEN);
			ret = mmc_set_blocklen(sdhci_host, MMC_MAX_BLOCK_LEN);
			if (ret) {
				trace(EMMC, EMMC_SET_BLOCKLEN_FAIL);
				printf("set blocklen fail\n");
				continue;
			}
			trace(EMMC, EMMC_SET_BLOCKLEN_SUCCESS);

			break;
		}

		if (i < clk_cnt)
			emmc_card_initialized = 1;
		else
			return -1;

		trace(EMMC, EMMC_INIT_FINISH);
	}

	ret = update_delayline_setting(sdhci_host);
	if (ret) {
		printf("update delayline setting fail\n");
	}
	/* set bus_width both card & host */
	if (current_bus_width[current_flash] != bus_width) {
		ret = emmc_select_bus_width(sdhci_host, bus_width);
		if (ret) {
			printf("set card bus_width to %d\n fail\n", bus_width);
			goto dummy;
		}
		sdhci_set_bus_width(sdhci_host, bus_width);
		trace(EMMC, EMMC_SET_SWITCH_BUS_WIDTH);
		current_bus_width[current_flash] = bus_width;
	}

	/* set clock to target freq */
	if (current_clock[current_flash] != clk) {
		if (clk == LEGACY_EMMC_CLK) {
			/* mmc 25M legacy mode input delay */
			set_emmc_25M_legacy_delayline(sdhci_host);
		}
		if (clk == HS_EMMC_CLK) {
			ret = mmc_select_mode(sdhci_host, MMC_HS);
			if (ret) {
				goto dummy;
			}
		} else {
			ret = sdhci_set_clock(sdhci_host, clk, CLK_200M);
			if (ret) {
				printf("set clock to %d\n fail\n", clk);
				goto dummy;
			}
		}

		trace(EMMC, EMMC_SET_SWITCH_CLK);
		current_clock[current_flash] = clk;
	}

	if(!((get_boot_mode(get_chip_mode()) == FLASH_EMMC) && !restore_fail)) {
		mem_set((void *)emmc_ext_csd, 0, EXT_CSD_LEN);
		if (mmc_send_ext_csd(sdhci_host, (char *)emmc_ext_csd))
			printf("mmc_send_ext_csd return fail\n");
		else {
			ext_csd_ready = 1;
			part_switch_time = (u8)emmc_ext_csd[EXT_CSD_PART_SWITCH_TIME];
			emmc_part_conf = (u8)emmc_ext_csd[EXT_CSD_PART_CONF];
		}
	}

#if defined BOOT_PARTITION_TEST && defined WRITE_TEST
	test_mmc_write_boot_part_bin(sdhci_host);
	set_boot_partion_transfer(sdhci_host, 1);
	while(1);
#endif

#if defined ERASE_TEST && defined WRITE_TEST
	#if 1
	u32 flash_addr = 0, erase_len = 0;
	info("-- mmc_erase_t: start\n");
	flash_addr = EMMC_GPT_SIZE;
	erase_len  = (2*SLOT_SIZE_EMMC_SBL) + (2*SLOT_SIZE_EMMC_SPL) + (2*SLOT_SIZE_EMMC_AUTOSAR);
	ret = mmc_erase_t(sdhci_host, flash_addr/MMC_MAX_BLOCK_LEN, erase_len/MMC_MAX_BLOCK_LEN, MMC_TRIM_ARG);
	info("erase emmc ret:%d:  addr:0x%x len:0x%x\n", ret, flash_addr, erase_len);
	while(1);
	#else
	// mmc_read_blocks(sdhci_host, (void *)0x300000, 0x11f90000, 10); //test ADDRESS_OUT_OF_RANGE
	test_mmc_write_slota_bin(sdhci_host);
	mmc_read_blocks(sdhci_host, (void *)0x300000, 0x800, 1);
	mmc_erase_t(sdhci_host, 0x800, 1, MMC_TRIM_ARG);
	mmc_read_blocks(sdhci_host, (void *)0x300000, 0x800, 1);//read data is 0
	mmc_read_blocks(sdhci_host, (void *)0x300000, 0x801, 1);
	mmc_erase_t(sdhci_host, 0x801, 1, MMC_DISCARD_ARG); //No data loss, 通常与sanitize配合使用
	mmc_read_blocks(sdhci_host, (void *)0x300000, 0x801, 1);//read data is raw data
	mmc_erase_t(sdhci_host, 0x800, 0x1C00, MMC_TRIM_ARG);
	mmc_read_blocks(sdhci_host, (void *)0x300000, 0x800, 0x1C00);//read data is 0
	while(1);
	#endif
#endif

#ifdef WRITE_TEST
	test_mmc_write_slota_bin(sdhci_host);
	test_mmc_write_slotb_bin(sdhci_host);
	set_boot_partion_transfer(sdhci_host, 0);
	while(1);
#endif

#ifdef EMMC_PART_SWTICH_TEST
	{
		int ret_test = -1;
		//switch to part1 test write
		ret_test = mmc_switch_part(sdhci_host, 1);
		if (ret_test)
			printf("EMMC_PART_SWTICH_TEST switch failed\n");
		for (int i = 0; i < 512 / 4; i++)
			*(u32 *)(&emmc_ext_csd[i * 4]) = i + 1;
		ret_test = mmc_write_blocks(sdhci_host, 512, 1, (void *)emmc_ext_csd);
		if (ret_test)
			printf("EMMC_PART_SWTICH_TEST write failed\n");

		//ret_test = mmc_write_blocks(sdhci_host, 513, 2, (void *)SYS_OCM_BASE + 0x600);
		//if (ret_test)
		//	printf("EMMC_PART_SWTICH_TEST write ocm data failed\n");
		//after write switch to uda
		ret_test = mmc_switch_part(sdhci_host, 0);
		if (ret_test)
			printf("EMMC_PART_SWTICH_TEST switch failed after write\n");
	}
#endif

#ifdef EMMC_ADDRESSING_64_SPACE_TEST
	{
		int ret_test = -1;
#if 0		//use EMMC_PART_SWTICH_TEST write some data to boot partition first
		ret_test = mmc_switch_part(sdhci_host, 1);
		if (ret_test)
			printf("ADDRESSING_64 EMMC_PART_SWTICH_TEST switch failed\n");
#endif
		ret_test = mmc_read_blocks(sdhci_host, (void *)0x40100000, 512, 1);
		if (ret_test)
			printf("EMMC_ADDRESSING_64_SPACE test read failed\n");
#if 0
		ret_test = mmc_switch_part(sdhci_host, 0);
		if (ret_test)
			printf("ADDRESSING_64 EMMC_PART_SWTICH_TEST switch failed after write\n");
#endif
		printf("EMMC_ADDRESSING_64_SPACE finished\n");
		for (int i = 0; i < 16; i++)
			printf("2---%d:0x%x\n", i, *((u32 *)(0x40100000+ i* 4)));
	}
#endif

dummy:
	return ret;
}


extern void sd_pins_config(void);

int sd_init(u32 clk, u32 bus_width)
{
	int ret, i;
	int clk_cnt = sizeof(freqs) / sizeof(freqs[0]);
	void *sdhci_host = (void *)(SD_MST1_BASE + SRS_BASE_OFFSET);

	trace(SDCARD, SD_START_INIT);

	if (!sd_card_initialized) {
		/* pin config */
		printf("\r\nstart init sd\r\n");
		/* set clk source to 200M is default, needn't configure*/

		sd_pins_config();

		for (i = 0; i < clk_cnt; i++) {
			ret  = sdhci_host_init(sdhci_host, CARD_SD);
			if (ret) {
				printf("sd host init fail\r\n");
				continue;
			}

			ret = sdhci_host_start(sdhci_host, CARD_SD);
			if (ret) {
				printf("sd host start fail\r\n");
				trace(SDCARD, SD_HOST_INIT_FAIL);
				continue;
			}
			trace(SDCARD, SD_HOST_INIT_SUCCESS);

			/* enable low than 400Khz to initialize sd card */
			ret = sdhci_set_clock(sdhci_host, freqs[i], CLK_200M);
			if (ret) {
				printf("set clock to %d fail\r\n", freqs[i]);
				trace(SDCARD, SD_SET_INIT_CLK_FAIL);
				continue;
			}
			trace(SDCARD, SD_SET_INIT_CLK_SUCCESS);

			/* card detect, if no card detected, we still try init */
			// ret = sdhci_card_detection(sdhci_host);
			// if (!ret) {
			// 	printf("the card detect fail\r\n");
			// }

			ret = sd_init_card(sdhci_host, CARD_SD);
			if (ret) {
				printf("sd init card fail\r\n");
				trace(SDCARD, SD_CARD_INIT_FAIL);
				continue;
			}
			trace(SDCARD, SD_CARD_INIT_SUCCESS);

			ret = mmc_set_blocklen(sdhci_host, MMC_MAX_BLOCK_LEN);
			if (ret) {
				printf("set blocklen fail\r\n");
				continue;
			}

			break;
		}

		if (i < clk_cnt)
			sd_card_initialized = 1;
		else
			return -1;

		printf("init sd success\r\n");
	}

	ret = update_delayline_setting(sdhci_host);
	if (ret) {
		printf("update delayline setting fail\n");
	}
	/* set bus_width both card & host */
	if (current_bus_width[current_flash] != bus_width) {
		ret = sd_select_bus_width(sdhci_host, bus_width);
		if (ret) {
			printf("set sd card bus_width to %d fail\r\n", bus_width);
			goto dummy;
		}
		sdhci_set_bus_width(sdhci_host, bus_width);

		current_bus_width[current_flash] = bus_width;
	}

	/* set clock to target freq */
	if (current_clock[current_flash] != clk) {
		ret = sdhci_set_clock(sdhci_host, clk, CLK_200M);
		if (ret) {
			printf("setting clock to %d fail\r\n", clk);
			trace(SDCARD, SD_SET_TRANS_CLK_FAIL);
			goto dummy;
		}
		trace(SDCARD, SD_SET_TRANS_CLK_SUCCESS);

		current_clock[current_flash] = clk;
	}

	trace(SDCARD, SD_INIT_FINISH);

dummy:
	return ret;
}

int emmc_part_info_init(struct storage_partition *safety_parts, u32 s_nparts, struct storage_partition *main_parts, u32 m_nparts)
{
	u32 i, j = 0;

	debug("emmc_part_info_init: s_nparts=%u, m_nparts=%u\n", s_nparts, m_nparts);
	if (s_nparts + m_nparts > MAX_PARTITION_NUM) {
		printf("Partition count exceeds maximum mapping limit\n");
		return -1;
	}
	if (safety_parts != NULL) {
		for (i = 0; i < s_nparts; i++) {
			//for (; j < MAX_PARTITION_NUM; j++) {
				strncpy((char *)emmc_part_infos[j].name,
					(const char *)safety_parts[i].name, MAX_LEN_PARTITION_NAME);
				debug("safety_parts[%u].name=%s\n", i, safety_parts[i].name);
				emmc_part_infos[j].nBlock =
					(u32)(safety_parts[i].size / MMC_MAX_BLOCK_LEN);
				emmc_part_infos[j].phy_start =
					(u32)(safety_parts[i].offset);
				emmc_part_infos[j].len =
					(u32)(safety_parts[i].size);
				j++;
			//}
		}
	}
	if (main_parts != NULL) {
		for (i = 0; i < m_nparts; i++) {
			//for (; j < MAX_PARTITION_NUM; j++) {
				strncpy((char *)emmc_part_infos[j].name,
					(const char *)main_parts[i].name, MAX_LEN_PARTITION_NAME);
				debug("main_parts[%u].name=%s\n", i, main_parts[i].name);
				emmc_part_infos[j].nBlock =
					(u32)(main_parts[i].size / MMC_MAX_BLOCK_LEN);
				emmc_part_infos[j].phy_start =
					(u32)(main_parts[i].offset);
				emmc_part_infos[j].len =
					(u32)(main_parts[i].size);
				j++;
			//}
		}
	}
	if(j == 0) {
		printf("No partition info found! safety_parts %p s_nparts %u main_nparts %p m_nparts %u\n", safety_parts, s_nparts, main_parts, m_nparts);
		return -1;
	}

	return 0;
}
struct part_map *emmc_get_partition(u8* part_name)
{
	int i;

	for (i = 0; i < MAX_PARTITION_NUM; i++) {
		if (strcmp((const char *)emmc_part_infos[i].name, (const char *)part_name) == 0) {
			return &emmc_part_infos[i];
		}
	}
	return NULL;
}
