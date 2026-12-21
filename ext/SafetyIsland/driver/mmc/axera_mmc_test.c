#include "sdhci_cdns.h"
#include "printf.h"
#include "mmc.h"
#include "ff.h"
#include "boot.h"
#include "timer.h"
#include "chip_reg.h"
#include "errno.h"

#ifdef WRITE_TEST
static inline void mem_set_t(void *start, u8 value, int len)
{
	u8 *begin = (u8 *)start;
	while (len--) {
		*begin++ = value;
	}
}

void test_mmc_rw(void *host)
{
	void *write_addr = (void *)0;
	void *read_addr = (void *)0x8000;
	int i;

	for (i = 0; i < 2048; i++) {
		*(u32 *)(write_addr + i * 4) = i;
	}
	mmc_write_blocks(host, 0, 16, write_addr);

	mmc_read_blocks(host, read_addr, 0, 16);
}

#if 1
void test_mmc_write_slota_bin(void *host)
{
	void *write_addr = NULL;
	u32 flash_addr = 0;
	u32 write_len = 0;
	int ret = 0;

	info("-- test_mmc_write_slota_bin: start\n");

	write_addr = (void *)0x220000;
	write_len  = 128*1024;
	flash_addr = EMMC_GPT_SIZE;
	ret = mmc_write_blocks(host, flash_addr/MMC_MAX_BLOCK_LEN, write_len/MMC_MAX_BLOCK_LEN, write_addr);
	info("write sbl ret:%d: ocm:0x%x --> emmc:0x%x size:0x%x\n", ret, write_addr, flash_addr, write_len);

	write_addr = (void *)0x240000;
	write_len  = 256*1024;
	flash_addr = FLASH_BASE_ADDR_EMMC_SPL;
	ret = mmc_write_blocks(host, flash_addr/MMC_MAX_BLOCK_LEN, write_len/MMC_MAX_BLOCK_LEN, write_addr);
	info("write spl ret:%d: ocm:0x%x --> emmc:0x%x size:0x%x\n", ret, write_addr, flash_addr, write_len);

	write_addr = (void *)0x280000;
	write_len  = 512*1024;
	flash_addr = FLASH_BASE_ADDR_EMMC_AUTOSAR;
	ret = mmc_write_blocks(host, flash_addr/MMC_MAX_BLOCK_LEN, write_len/MMC_MAX_BLOCK_LEN, write_addr);
	info("write rtos/barem ret:%d: ocm:0x%x --> emmc:0x%x size:0x%x\n", ret, write_addr, flash_addr, write_len);

	return;
}

void test_mmc_write_slotb_bin(void *host)
{
	void *write_addr = NULL;
	u32 flash_addr = 0;
	u32 write_len = 0;
	int ret = 0;

	info("-- test_mmc_write_slotb_bin: start\n");

	write_addr = (void *)0x220000;
	write_len  = 128*1024;
	flash_addr = EMMC_GPT_SIZE + SLOT_SIZE_EMMC_SBL;
	ret = mmc_write_blocks(host, flash_addr/MMC_MAX_BLOCK_LEN, write_len/MMC_MAX_BLOCK_LEN, write_addr);
	info("write sbl ret:%d: ocm:0x%x --> emmc:0x%x size:0x%x\n", ret, write_addr, flash_addr, write_len);

	write_addr = (void *)0x240000;
	write_len  = 256*1024;
	flash_addr = FLASH_BASE_ADDR_EMMC_SPL + SLOT_SIZE_EMMC_SPL;
	ret = mmc_write_blocks(host, flash_addr/MMC_MAX_BLOCK_LEN, write_len/MMC_MAX_BLOCK_LEN, write_addr);
	info("write spl ret:%d: ocm:0x%x --> emmc:0x%x size:0x%x\n", ret, write_addr, flash_addr, write_len);

	write_addr = (void *)0x280000;
	write_len  = 512*1024;
	flash_addr = FLASH_BASE_ADDR_EMMC_AUTOSAR + SLOT_SIZE_EMMC_AUTOSAR;
	ret = mmc_write_blocks(host, flash_addr/MMC_MAX_BLOCK_LEN, write_len/MMC_MAX_BLOCK_LEN, write_addr);
	info("write rtos/barem ret:%d: ocm:0x%x --> emmc:0x%x size:0x%x\n", ret, write_addr, flash_addr, write_len);

	return;
}
#else
void test_mmc_write_slota_bin(void *host)
{
	void *write_addr = (void *)0x300000;

	mmc_write_blocks(host, 0x800, 0x100, write_addr);
	mmc_write_blocks(host, 0xa00, 0x100, write_addr);
}

void test_mmc_write_slotb_bin(void *host)
{
	void *write_addr = (void *)0x320000;
	mmc_write_blocks(host, 0x900, 0x100, write_addr);
	mmc_write_blocks(host, 0xb00, 0x100, write_addr);
}
#endif

void test_mmc_read_bin(void *host)
{
	void *read_addr = (void *)0x200000;
	mmc_read_blocks(host, read_addr, 0x800, 0x400);
}

int set_boot_partion_transfer(void *host, int boot_part)
{
	int ret,i;
	u8 part_conf;
	u8 rst_func;
	u8 bus_conditions;
	struct mmc_cmd cmd;
	struct mmc_data data;
	int mmc_cmd_len = sizeof(struct mmc_cmd);
	char ext_csd[EXT_CSD_LEN];

	if (boot_part == 1) {
		part_conf = 0x49;
		rst_func = 0x1;
		bus_conditions = 0x9;//sdr 4bit
	} else if (boot_part == 2) {
		part_conf = 0x52;
		rst_func = 0x1;
		bus_conditions = 0x9;//sdr 4bit
	} else {
		part_conf = 0x0;
		rst_func = 0x1;
		bus_conditions = 0x0;
	}

	ret = mmc_switch(host, EXT_CSD_CMD_SET_NORMAL, EXT_CSD_PART_CONF,
				 part_conf);
	if (ret) {
		info("set ext_csd[179] fail\n");
	}

	ret = mmc_switch(host, EXT_CSD_CMD_SET_NORMAL, EXT_CSD_RST_n_FUNCTION,
				 rst_func);
	if (ret) {
		info("set ext_csd[162] fail\n");
	}

	ret = mmc_switch(host, EXT_CSD_CMD_SET_NORMAL, EXT_CSD_BOOT_BUS_CONDITIONS,
				 bus_conditions);
	if (ret) {
		info("set ext_csd[177] fail\n");
	}

	/* Get the Card Status Register */
	mem_set_t(&cmd, 0, mmc_cmd_len);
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
	part_conf = 0;
	rst_func = 0;
	bus_conditions = 0;
	part_conf = ext_csd[EXT_CSD_PART_CONF];
	rst_func = ext_csd[EXT_CSD_RST_n_FUNCTION];
	bus_conditions = ext_csd[EXT_CSD_BOOT_BUS_CONDITIONS];
	info("part_conf: 0x%x, rst_func: 0x%x, bus_conditions: 0x%x\n", part_conf,rst_func,bus_conditions);

	for(i = 0; i < 300; i++)
		info("ext_csd[%d]: 0x%x\r\n", i, ext_csd[i]);
	return 0;
}
#endif

#ifdef BOOT_PARTITION_TEST
int mmc_read_boot_blocks(void *host, void *dest, u8 partition,
		u32 start, u32 blkcnt)
{
	int ret;
	u8 part_conf;
	struct mmc_cmd cmd;
	struct mmc_data data;
	int mmc_cmd_len = sizeof(struct mmc_cmd);
	char ext_csd[EXT_CSD_LEN];
	u8 part_config;

	/* Get the Card Status Register */
	mem_set_t(&cmd, 0, mmc_cmd_len);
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

	part_config = ext_csd[EXT_CSD_PART_CONF];

	part_conf = (part_config & (~EXT_CSD_PARTITION_ACCESS_MASK)) |
			EXT_CSD_PARTITION_ACCESS(partition);
	ret = mmc_switch(host, EXT_CSD_CMD_SET_NORMAL, EXT_CSD_PART_CONF,
			 part_conf);
	if (ret)
		return ret;

	ret = mmc_read_blocks(host, dest, start, blkcnt);

	return ret;
}

int mmc_write_boot_blocks(void *host, void *src, u8 partition,
		u32 start, u32 blkcnt)
{
	int ret;
	u8 part_conf;

	part_conf = EXT_CSD_BOOT_ACK(1) |
		    EXT_CSD_BOOT_PART_NUM(1) |
		    EXT_CSD_PARTITION_ACCESS(partition);

	ret = mmc_switch(host, EXT_CSD_CMD_SET_NORMAL, EXT_CSD_PART_CONF,
			 part_conf);
	if (ret)
		return ret;

	ret = mmc_write_blocks(host, start, blkcnt, src);

	return ret;
}


#if 1
void test_mmc_write_boot_part_bin(void *host)
{
	void *write_addr = NULL;
	u32 write_len = 0, flash_addr = 0;
	int ret = 0;

	info("-- test_mmc_write_boot_part_bin: start\r\n");

	write_addr = (void *)0x220000;
	write_len  = 128*1024;
	flash_addr = 0x0;
	ret = mmc_write_boot_blocks(host, write_addr, 1, flash_addr/MMC_MAX_BLOCK_LEN, write_len/MMC_MAX_BLOCK_LEN);
	info("write sbl to emmc boot1 ret:%d: ocm:0x%x --> addr:0x%x size:0x%x\r\n", ret, write_addr, flash_addr, write_len);

	flash_addr = 0x0 + SLOT_SIZE_EMMC_SBL;
	ret = mmc_write_boot_blocks(host, write_addr, 1, flash_addr/MMC_MAX_BLOCK_LEN, write_len/MMC_MAX_BLOCK_LEN);
	info("write sbl to emmc boot1 ret:%d: ocm:0x%x --> addr:0x%x size:0x%x\r\n", ret, write_addr, flash_addr, write_len);

	flash_addr = 0x0;
	ret = mmc_write_boot_blocks(host, write_addr, 2, flash_addr/MMC_MAX_BLOCK_LEN, write_len/MMC_MAX_BLOCK_LEN);
	info("write sbl to emmc boot2 ret:%d: ocm:0x%x --> addr:0x%x size:0x%x\r\n", ret, write_addr, flash_addr, write_len);

}
#else
void test_mmc_write_boot_part_bin(void *host)
{
	void *write_addr = (void *)0x300000;
	mmc_write_boot_blocks(host, write_addr, 1, 0x0, 0x200);
	mmc_write_boot_blocks(host, write_addr, 2, 0x0, 0x200);
}
#endif

#endif


#if 0
static FATFS fs;
static FIL fil;

void jump_to_execute(u32 start_addr);
int sdcard_read(u32 offset, u32 size, char *buf);


void sd_fat32_test()
{
	int ret;
	UINT bw;
	#define BUF ((void *)0x40000000)
	#define SIZE 10240
	#define OFFSET 0

	info("sd fat32 test\r\n");

	ret = sd_init(25000000, 1);
	if(ret < 0) {
		err("sd init failed\r\n");
		goto ERROR;
	}
	info("sd init sucess\r\n");

	ret = f_mount(&fs, "0:", 1); //mount first logic partition
	if(ret == FR_NO_FILESYSTEM) {
		err("mount fs failed\r\n");
		goto ERROR;
	}
	info("mount fs success\r\n");

	info("sd read file...\r\n");
#if 0
	ret = sdcard_read(OFFSET, SIZE, BUF);
	if(ret < 0) {
		err("sd read failed\r\n");
		goto ERROR;
	}
#else
	ret = f_open(&fil, "0:boot.bin", FA_OPEN_EXISTING | FA_READ);
	if(ret != FR_OK) {
		err("open file failed\r\n");
		goto ERROR;
	}

	ret = f_lseek(&fil, OFFSET);
	if(ret != FR_OK) {
		f_close(&fil);
		err("lseek file failed\r\n");
		goto ERROR;
	}

	ret = f_read(&fil, BUF, SIZE, &bw);
	if(ret != FR_OK) {
		f_close(&fil);
		err("read file failed\r\n");
		goto ERROR;
	}

	f_close(&fil);
#endif

	info("sd fat32 test sucess\r\n");

ERROR:
	while(1);
}


#ifdef WRITE_TEST
int mmc_write_blocks(void *host, u32 start, u32 blkcnt, const void *src);
int mmc_read_blocks(void *host, void *dst, u32 start, u32 blkcnt);

int mmc_rw_test(void *host)
{
	void *write_addr = (void *)0x40000000;
	void *read_addr = (void *)0x41000000;
	int i, ret;

	for (i = 0; i < 2048; i++) {
		*(u32 *)(write_addr + i * 4) = i;
	}

	info("write data to sd\r\n");
	ret = mmc_write_blocks(host, 0, 16, write_addr);
	if(ret < 0) {
		err("mmc write failed\r\n");
		return -1;
	}

	info("read data from sd\r\n");
	ret = mmc_read_blocks(host, read_addr, 0, 16);
	if(ret < 0) {
		err("mmc read failed\r\n");
		return -1;
	}

	for (i = 0; i < 2048; i++) {
		if (*(u32 *)(write_addr + i * 4) != *(u32 *)(read_addr + i * 4)) {
			err("compare data at offset:%d failed\r\n", i);
			return -1;
		}
	}
	info("sd write/read success\r\n");

	return 0;
}

void sd_raw_test()
{
	int ret;
	void *sdhci_host = (void *)(SD_MST1_BASE + SRS_BASE_OFFSET);

	info("sd raw data rw test\r\n");

	ret = sd_init(25000000, 1);
	if(ret < 0) {
		err("sd init failed\r\n");
		goto ERROR;
	}
	info("sd init sucess\r\n");

	ret = mmc_rw_test(sdhci_host);
	if(ret < 0) {
		err("sd raw test failed\r\n");
		goto ERROR;
	}

	info("sd raw test sucess\r\n");

ERROR:
	while(1);
}
#endif


void sd_boot_test()
{
	int start_addr = 0;

	info("sd boot test\r\n");

	start_addr = flash_boot(FLASH_SD);
	if(start_addr <= 0) {
		err("start addr <= 0\r\n");
		while(1);
	}

	info("\r\njump to spl, addr:%p\r\n", start_addr);
	jump_to_execute(start_addr);

	info("shouldn't excute here\r\n");
	while(1);
}
#endif

#ifdef ERASE_TEST
#define MMC_CMD_ERASE_GROUP_START	35
#define MMC_CMD_ERASE_GROUP_END		36
#define MMC_CMD_ERASE			38
ulong mmc_erase_t(void *host, ulong start, ulong blkcnt, unsigned int arg)
{
	struct mmc_cmd cmd;
	ulong end;
	int error, start_cmd, end_cmd;

	end = start + blkcnt - 1;

	start_cmd = MMC_CMD_ERASE_GROUP_START;
	end_cmd = MMC_CMD_ERASE_GROUP_END;

	cmd.cmdidx = start_cmd;
	cmd.cmdarg = start;
	cmd.resp_type = MMC_RSP_R1;

	error = sdhci_send_cmd(host, &cmd, NULL);
	if (error)
		goto err_out;

	cmd.cmdidx = end_cmd;
	cmd.cmdarg = end;

	error = sdhci_send_cmd(host, &cmd, NULL);
	if (error)
		goto err_out;

	cmd.cmdidx = MMC_CMD_ERASE;
	cmd.cmdarg = arg;
	cmd.resp_type = MMC_RSP_R1b;

	error = sdhci_send_cmd(host, &cmd, NULL);
	if (error)
		goto err_out;

	return 0;

err_out:
	info("mmc erase failed\n");
	return error;
}
#endif