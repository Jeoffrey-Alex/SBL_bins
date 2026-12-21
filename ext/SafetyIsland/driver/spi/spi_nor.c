#include <stdint.h>
#include "spi_nor.h"
#include "dw_spi.h"
#include "timer.h"
#include "trace.h"
#include "boot.h"
#include "printf.h"
#include "board.h"
#include "spi_hyper.h"

u32 spinor_rx_sample_delay[3] = {0};
u32 spinor_phy_setting[3] = {0};

struct spinor_device spinor = {
	.sector_size = SPINOR_ERASE_SIZE, //for default
	.page_size = SPINOR_PAGE_SIZE, //for default
};

#define SPINOR_READ_SR_DEFAULT		SPINOR_READ_REG_OP(SPINOR_OP_RDSR, 1, 0) // val, buf update during use
#define SPINOR_WRITE_SR_DEFAULT		SPINOR_WRITE_REG_OP(SPINOR_OP_WRSR, 1, NULL) // val, buf update during use
#define SPINOR_WRITE_EN_DEFAULT		SPINOR_WRITE_REG_OP(SPINOR_OP_WREN, 0, NULL)
#define SPINOR_WRITE_DI_DEFAULT		SPINOR_WRITE_REG_OP(SPINOR_OP_WRDI, 0, NULL)
#define SPINOR_RESET_EN_DEFAULT		SPINOR_WRITE_REG_OP(SPINOR_OP_RSTEN, 0, NULL)
#define SPINOR_RESET_DEFAULT		SPINOR_WRITE_REG_OP(SPINOR_OP_RESET, 0, NULL)
#define SPINOR_BLK_ERASE_DEFAULT	SPINOR_BLK_ERASE_OP(0)
#define SPINOR_READ_DATA_DEFAULT 	SPINOR_READ_DATA_OP(0, 0, 0)
#define SPINOR_WRITE_DATA_DEFAULT 	SPINOR_PROG_LOAD(0, 0, 0)

int spinor_qe_rdsr = 0x35;
int spinor_qe_wrsr = 0x31;
int spinor_qe_bit = 1;
// for w25q128jw
#define SPINOR_READ_SR_W25Q			SPINOR_READ_SR_DEFAULT
#define SPINOR_WRITE_SR_W25Q		SPINOR_WRITE_SR_DEFAULT
#define SPINOR_WRITE_EN_W25Q		SPINOR_WRITE_EN_DEFAULT
#define SPINOR_WRITE_DI_W25Q 		SPINOR_WRITE_DI_DEFAULT
#define SPINOR_RESET_EN_W25Q		SPINOR_RESET_EN_DEFAULT
#define SPINOR_RESET_W25Q			SPINOR_RESET_DEFAULT
#define SPINOR_BLOCK_ERASE_W25Q		SPINOR_BLK_ERASE_OP(0) // addr update during use
#define SPINOR_READ_DATA_W25Q		SPINOR_READ_DATA_OP_X4(0, 0, 0) //addr, buf, len update during use
#define SPINOR_WRITE_DATA_W25Q		SPINOR_PROG_LOAD_X4(0, 0, 0) //addr, buf, len update during use
static int w25q128_init(struct spinor_device *spinor);

//for gd25f64f
#define SPINOR_READ_SR_GD25F		SPINOR_READ_SR_DEFAULT
#define SPINOR_WRITE_SR_GD25F		SPINOR_WRITE_SR_DEFAULT
#define SPINOR_WRITE_EN_GD25F		SPINOR_WRITE_EN_DEFAULT
#define SPINOR_WRITE_DI_GD25F 		SPINOR_WRITE_DI_DEFAULT
#define SPINOR_RESET_EN_GD25F		SPINOR_RESET_EN_DEFAULT
#define SPINOR_RESET_GD25F			SPINOR_RESET_DEFAULT
#define SPINOR_BLOCK_ERASE_GD25F	SPINOR_BLK_ERASE_OP(0) // addr update during use
#define SPINOR_READ_DATA_GD25F		SPINOR_READ_DATA_OP_X4(0, 0, 0) //addr, buf, len update during use
#define SPINOR_WRITE_DATA_GD25F		SPINOR_PROG_LOAD_X4(0, 0, 0) //addr, buf, len update during use
static int gd25f64f_init(struct spinor_device *spinor);
static int gd25lq64_init(struct spinor_device *spinor);
const struct flash_info spi_nor_ids[] = {
	{	.name = "w25q128jw", .id = {0xef, 0x60, 0x18}, .id_len = 3, .sector_size = 4 * 1024, .n_sectors = 4096, .page_size = 256, \
		//.flash = (SECT_4K | SPI_NOR_DUAL_READ | SPI_NOR_QUAD_READ | SPI_NOR_HAS_LOCK | SPI_NOR_HAS_TB),
		.read_sr = SPINOR_READ_SR_W25Q, .write_sr = SPINOR_WRITE_SR_W25Q, .write_en = SPINOR_WRITE_EN_W25Q, .write_ds = SPINOR_WRITE_DI_W25Q, \
		.block_erase = SPINOR_BLOCK_ERASE_W25Q, .read_data = SPINOR_READ_DATA_W25Q, .write_data = SPINOR_WRITE_DATA_W25Q, \
		.reset_en = SPINOR_RESET_EN_W25Q, .reset = SPINOR_RESET_W25Q,
		.init = w25q128_init,
	},
	{	.name = "s26hs", .id = {0xef, 0x60, 0x18}, .id_len = 3, .sector_size = 64 * 1024, .n_sectors = 256, .page_size = 256, \
		//.flash = (SECT_4K | SPI_NOR_DUAL_READ | SPI_NOR_QUAD_READ | SPI_NOR_HAS_LOCK | SPI_NOR_HAS_TB),
		.read_sr = SPINOR_READ_SR_S26HS, .write_sr = SPINOR_WRITE_SR_S26HS, .write_en = SPINOR_WRITE_EN_S26HS, .write_ds = SPINOR_WRITE_DI_S26HS, \
		.block_erase = SPINOR_BLOCK_ERASE_S26HS, .read_data = SPINOR_READ_DATA_S26HS, .write_data = SPINOR_WRITE_DATA_S26HS, \
		.reset_en = SPINOR_RESET_EN_S26HS, .reset = SPINOR_RESET_S26HS,
		.init = s26hs_init,
	},
	{	.name = "gd25f64f", .id = {0xc8, 0x43, 0x17}, .id_len = 3, .sector_size = 4 * 1024, .n_sectors = 2048, .page_size = 256, \
		//.flash = (SECT_4K | SPI_NOR_DUAL_READ | SPI_NOR_QUAD_READ | SPI_NOR_HAS_LOCK | SPI_NOR_HAS_TB),
		.read_sr = SPINOR_READ_SR_GD25F, .write_sr = SPINOR_WRITE_SR_GD25F, .write_en = SPINOR_WRITE_EN_GD25F, .write_ds = SPINOR_WRITE_DI_GD25F, \
		.block_erase = SPINOR_BLOCK_ERASE_GD25F, .read_data = SPINOR_READ_DATA_GD25F, .write_data = SPINOR_WRITE_DATA_GD25F, \
		.reset_en = SPINOR_RESET_EN_GD25F, .reset = SPINOR_RESET_GD25F,
		.init = gd25f64f_init,
	},
	{	.name = "gd25lq64f", .id = {0xc8, 0x60 , 0x17}, .id_len = 3, .sector_size = 4 * 1024, .n_sectors = 2048, .page_size = 256, \
		//.flash = (SECT_4K | SPI_NOR_DUAL_READ | SPI_NOR_QUAD_READ | SPI_NOR_HAS_LOCK | SPI_NOR_HAS_TB),
		.read_sr = SPINOR_READ_SR_GD25F, .write_sr = SPINOR_WRITE_SR_GD25F, .write_en = SPINOR_WRITE_EN_GD25F, .write_ds = SPINOR_WRITE_DI_GD25F, \
		.block_erase = SPINOR_BLOCK_ERASE_GD25F, .read_data = SPINOR_READ_DATA_GD25F, .write_data = SPINOR_WRITE_DATA_GD25F, \
		.reset_en = SPINOR_RESET_EN_GD25F, .reset = SPINOR_RESET_GD25F,
		.init = gd25lq64_init,
	},
	{ },
};


static int spinor_read_reg_default(u32 flash_type, u8 opcode, int len, u8 *buf)
{
	struct spi_mem_op op = SPINOR_READ_REG_OP(opcode, len, buf);
	return spi_mem_exec_op(flash_type, &op);
}

static int spinor_write_reg_default(u32 flash_type, u8 opcode, int len, u8 *buf)
{
	struct spi_mem_op op = SPINOR_WRITE_REG_OP(opcode, len, buf);
	return spi_mem_exec_op(flash_type, &op);
}

static int read_sr(u32 flash_type, void *val)
{
	struct spi_mem_op op = spinor.read_sr;
	op.data.buf.in = val;
	return spi_mem_exec_op(flash_type, &op);
}

static int write_sr(u32 flash_type, u8 val)
{
	struct spi_mem_op op = spinor.write_sr;
	op.data.buf.out = &val;
	return spi_mem_exec_op(flash_type, &op);
}

int write_enable(u32 flash_type)
{
	struct spi_mem_op op = spinor.write_enable;
	return spi_mem_exec_op(flash_type, &op);
}

static int write_disable(u32 flash_type)
{
	struct spi_mem_op op = spinor.write_disable;
	return spi_mem_exec_op(flash_type, &op);
}

static int spinor_wait_till_ready(u32 flash_type)
{
	unsigned long timeout = 100000; //MAX = 1600ms for 32K blk erase
	u8 sr = 0;
	int ret;

	while (timeout) {
		timeout--;
		ret = read_sr(flash_type, &sr);
		if (ret < 0)
			return ret;

		if(!(sr & SR_WIP))
			break;
	}

	if(timeout == 0)
		return -1;

	return 0;
}

static int spinor_read_data(u32 flash_type, u32 addr, u32 len, u8 *buf)
{
	struct spi_mem_op op = spinor.read_data;
	u32 remaining = len;
	int ret;

	op.addr.val = addr;
	op.data.buf.in = buf;

	while (remaining) {
		op.data.nbytes = remaining;
		ret = spi_mem_adjust_op_size(&op);
		if (ret)
			return ret;

		ret = spi_mem_exec_op(flash_type, &op);
		if (ret)
		{
			trace(NOR, NOR_READ_DATA_FAIL);
			return ret;
		}

		op.addr.val += op.data.nbytes;
		remaining -= op.data.nbytes;
		op.data.buf.in += op.data.nbytes;
	}
	return len;
}

const struct flash_info *spinor_read_id(u32 flash_type, u8 *buf)
{
	int ret;
	const struct flash_info	*flsinfo;
	struct spi_mem_op op = SPINOR_RDID_OP(buf, SPINOR_MAX_ID_LEN);

	ret = spi_mem_exec_op(flash_type, &op);
	if(ret < 0)
		return NULL;

	printf("spinor_read_id: %02x %02x %02x\n", buf[0], buf[1], buf[2]);
	flsinfo = spi_nor_ids;
	for (; flsinfo->name; flsinfo++) {
		if (flsinfo->id_len) {
			if (!ax_memcmp(flsinfo->id, buf, flsinfo->id_len))
				return flsinfo;
		}
	}
	return NULL;
}

static int spinor_write_data(u32 flash_type, u32 addr, u32 len, const u8 *buf)
{
	int ret;
	struct spi_mem_op op = spinor.write_data;

	op.data.nbytes = len;
	ret = spi_mem_adjust_op_size(&op);
	if (ret)
		return ret;

	op.addr.val = addr;
	op.data.buf.out = buf;
	op.data.nbytes = len < op.data.nbytes ? len : op.data.nbytes;

	ret = spi_mem_exec_op(flash_type, &op);
	if (ret)
		return ret;

	return op.data.nbytes;
}

static int spinor_erase_sector(u32 flash_type, u32 addr)
{
	struct spi_mem_op op = spinor.block_erase;
	op.addr.val = addr;

	return spi_mem_exec_op(flash_type, &op);
}

int spinor_erase(u32 flash_type, u32 addr, int nsec_size)
{
	int ret = 0;

	while (nsec_size > 0) {
		write_enable(flash_type);

		ret = spinor_erase_sector(flash_type, addr);
		if (ret)
			goto erase_err;

		addr += spinor.sector_size;
		nsec_size -= spinor.sector_size;

		ret = spinor_wait_till_ready(flash_type);
		if (ret)
			goto erase_err;
	}

erase_err:
	write_disable(flash_type);

	return ret;
}

int spinor_unlock_block(u32 flash_type)
{
	int ret;
	u8 val;

	ret = read_sr(flash_type, &val);
	if (ret < 0)
		return ret;

	write_enable(flash_type);
	val &= ~(SR_BP0 | SR_BP1 | SR_BP2 | SR_TB);
	write_sr(flash_type, val);

	ret = spinor_wait_till_ready(flash_type);
	if (ret)
		return ret;

	return 0;
}

int spinor_write(u32 flash_type, u32 addr, u32 len, const u8 *buf)
{
	u32 page_offset, page_remain, i;
	int ret = 0;

	for (i = 0; i < len; ) {
		int written;
		u32 offset = addr + i;

		page_offset = offset & (spinor.page_size - 1);
		/* the size of data remaining on the first page */
		page_remain = (spinor.page_size - page_offset) < (len - i) ? \
		(spinor.page_size - page_offset) : (len - i);

		write_enable(flash_type);
		ret = spinor_write_data(flash_type, offset, page_remain, buf + i);
		if (ret < 0)
			goto write_err;
		written = ret;

		ret = spinor_wait_till_ready(flash_type);
		if (ret < 0)
			goto write_err;
		i += written;
	}

write_err:
	return ret;
}

int spinor_read(u32 flash_type, u32 addr, u32 len, u8 *buf)
{
	return spinor_read_data(flash_type, addr, len, buf);
}

int spinor_reset(u32 flash_type)
{
	int ret;
	ret = spi_mem_exec_op(flash_type, &spinor.reset_en);
	if (ret < 0)
		return ret;
	ret = spi_mem_exec_op(flash_type, &spinor.reset);
	if (ret < 0)
		return ret;
	/* bug fix: RESET cmd needs an recover time */
	udelay(100);

	return 0;
}

//w25q
static int spinor_quad_enable(u32 flash_type, u8 enable)
{
	int ret;
	u8 val;

	write_enable(flash_type);
	ret = spinor_read_reg_default(flash_type, spinor_qe_rdsr, 1, &val);
	if (ret < 0)
		return ret;

	if (enable) {
		if (val & (1 << spinor_qe_bit))
			return 0;
		val |= 1 << spinor_qe_bit;
	} else {
		if (!(val & (1 << spinor_qe_bit)))
			return 0;
		val &= ~(1 << spinor_qe_bit);
	}

	spinor_write_reg_default(flash_type, spinor_qe_wrsr, 1, &val);
	ret = spinor_wait_till_ready(flash_type);
	if (ret)
		return ret;

	return 0;
}
//gd25lq
static int gd25lq64_quad_enable(u32 flash_type, u8 enable)
{
	int ret;
	u8 val[2];

	write_enable(flash_type);
	ret = spinor_read_reg_default(flash_type, 0x05, 1, &val[0]);
	if (ret < 0)
		return ret;

	ret = spinor_read_reg_default(flash_type, spinor_qe_rdsr, 1, &val[1]);
	if (ret < 0)
		return ret;

	if (enable) {
		if (val[1] & (1 << spinor_qe_bit))
			return 0;
		val[1] |= 1 << spinor_qe_bit;
	} else {
		if (!(val[1] & (1 << spinor_qe_bit)))
			return 0;
		val[1] &= ~(1 << spinor_qe_bit);
	}

	spinor_write_reg_default(flash_type, 0x01, 2, val);
	ret = spinor_wait_till_ready(flash_type);
	if (ret)
		return ret;

	return 0;
}
static int w25q128_init(struct spinor_device *spinor)
{
	return spinor_quad_enable(spinor->flash_type, 1);
}

static int gd25f64f_init(struct spinor_device *spinor)
{
	return spinor_quad_enable(spinor->flash_type, 1);
}
static int gd25lq64_init(struct spinor_device *spinor)
{
	return gd25lq64_quad_enable(spinor->flash_type, 1);
}
#if SPINOR_TEST
int spinor_test(u32 flash_type, int n)
{
	int ret;
	u8 buf[1000];
	u8 rdbuf[1000];
	for(int i = 0; i<1000; i++) {
		buf[i] = (u8)(i*n);
		rdbuf[i] = 0x5a;
	}
	printf("spinor_erase addr 0 len 4096\r\n");
	ret = spinor_erase(flash_type, 0, 4096);
	if(ret < 0) {
		printf("spinor_erase ret = %d \r\n", ret);
		return ret;
	}
	printf("spinor_write addr 0 len 1000\r\n");
    spinor_write(flash_type, 0, 1000, buf);
	if(ret < 0) {
		printf("spinor_write ret = %d \r\n", ret);
		return ret;
	}
	printf("spinor_read addr 0 len 1000\r\n");
	spinor_read(flash_type, 0, 1000, rdbuf);
	if(ret < 0) {
		printf("spinor_read ret = %d \r\n", ret);
		return ret;
	}
	printf("dump readdata:\r\n");
	for(int i = 0; i<1000; i++)
		printf("%x ", rdbuf[i]);
	printf("\r\nspinor finish!\r\n");
	//while(1);
	return 0;
}
#endif

#if 0
int spinor_op_is_octal_dtr(const struct spi_mem_op *op)
{
	return  op->cmd.buswidth == 8 && op->cmd.dtr &&
		op->addr.buswidth == 8 && op->addr.dtr &&
		op->data.buswidth == 8 && op->data.dtr;
}

static int spi_nor_macronix_octal_dtr_enable(u32 flash_type)
{
	int ret;
	struct spi_mem_op op;
	u8 buf[1];
	u8 id[SPINOR_MAX_ID_LEN];

	// if (!spinor_qe_cfg_parsred)
	// 	return 0;

	// printf("%s\r\n", __func__);
	write_enable(flash_type);

	*buf = SPINOR_REG_MXIC_DC_20;
	op = (struct spi_mem_op)
		SPI_MEM_OP(SPI_MEM_OP_CMD(SPINOR_OP_WR_CR2, 1),
			   SPI_MEM_OP_ADDR(4, SPINOR_REG_MXIC_CR2_DC, 1),
			   SPI_MEM_OP_NO_DUMMY,
			   SPI_MEM_OP_DATA_OUT(1, buf, 1));

	ret = spi_mem_exec_op(flash_type, &op);
	if (ret)
		return ret;

	ret = spinor_wait_till_ready(flash_type);
	if (ret)
		return ret;

	write_enable(flash_type);

	*buf = SPINOR_REG_MXIC_OPI_DTR_EN;
	op = (struct spi_mem_op)
		SPI_MEM_OP(SPI_MEM_OP_CMD(SPINOR_OP_WR_CR2, 1),
			   SPI_MEM_OP_ADDR(4, SPINOR_REG_MXIC_CR2_MODE, 1),
			   SPI_MEM_OP_NO_DUMMY,
			   SPI_MEM_OP_DATA_OUT(1, buf, 1));
	ret = spi_mem_exec_op(flash_type, &op);
	if (ret) {
		// printf("Failed to enable octal DTR mode\n");
		return ret;
	}

	op = (struct spi_mem_op)
		SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, 0x9f60, 8, SPI_MEM_OP_DTR),
			   SPI_MEM_OP_EXT_ADDR(4, 0, 8, SPI_MEM_OP_DTR),
			   SPI_MEM_OP_EXT_DUMMY(8, 8, SPI_MEM_OP_DTR),
			   SPI_MEM_OP_EXT_DATA_IN(SPINOR_MAX_ID_LEN, id, 8, SPI_MEM_OP_DTR));
	ret = spi_mem_exec_op(flash_type, &op);
	if (ret)
		return ret;

	// printf("id:");
	// for (int i = 0; i < 6; i++)
	// 	printf("%02x ", id[i]);
	// printf("\r\n");

	return 0;
}

static int spinor_init_octal_dtr_enable(u32 flash_type)
{
	int ret;

	if (!(spinor_op_is_octal_dtr(&spinor.data_ops->read_data) &&
	 	  spinor_op_is_octal_dtr(&spinor.data_ops->write_data)))
		return 0;

	ret = flash_exec_pre_cmd(flash_type);
	if (ret < 0)
		return ret;

	spinor.ctrl_ops = &spinor_ctrl_ops_octal_dtr;
	return nor_get_cover_cmd();
}
#endif

#if SPINOR_DEBUG_ENABLE
#define SRC_OCM_ADDR 0x200000
#define DST_OCM_ADDR 0x300000
static void spinor_write_sbl(u32 flash_type, u32 addr, u32 len, u8 *buf)
{
	spinor_erase(flash_type, addr, len);
	spinor_write(flash_type, addr, len, buf);
	spinor_read(flash_type, addr, len, (u8 *)DST_OCM_ADDR);

	if (ax_memcmp((void *)DST_OCM_ADDR, (void *)buf, len) == 0)
		printf("spinor write sbl success\r\n");
	else
		printf("spinor write sbl failed\r\n");
}
#endif

int spinor_init(u32 flash_type, u32 clk, u32 buswidth)
{
	int ret;
	const struct flash_info *flsinfo = NULL;

	switch (clk) {
	case SPINOR_DEFAULT_CLK:
	default:
		spi_delay_init(flash_delay_setting[0]);
		break;

	case SPINOR_25M_CLK:
		spi_delay_init(flash_delay_setting[0]);
		break;

	case SPINOR_50M_CLK:
		spi_delay_init(flash_delay_setting[1]);
		break;
	}
	spi_hw_init(flash_type, clk);

	spinor.flash_type = flash_type;
	spinor.protocol = SPINOR_1S;
	spinor.read_sr = (struct spi_mem_op)SPINOR_READ_SR_DEFAULT;
	spinor.write_sr = (struct spi_mem_op)SPINOR_WRITE_SR_DEFAULT;
	spinor.write_enable = (struct spi_mem_op)SPINOR_WRITE_EN_DEFAULT;
	spinor.write_disable = (struct spi_mem_op)SPINOR_WRITE_DI_DEFAULT;
	spinor.block_erase = (struct spi_mem_op)SPINOR_BLK_ERASE_DEFAULT;
	spinor.read_data = (struct spi_mem_op)SPINOR_READ_DATA_DEFAULT;
	spinor.write_data = (struct spi_mem_op)SPINOR_WRITE_DATA_DEFAULT;
	spinor.reset_en = (struct spi_mem_op)SPINOR_RESET_EN_DEFAULT;
	spinor.reset = (struct spi_mem_op)SPINOR_RESET_DEFAULT;

	ret = spinor_reset(flash_type);
	if (ret < 0)
	{
		trace(NOR, NOR_RESET_FAIL);
		return ret;
	}
	// 1. match id
	flsinfo = spinor_read_id(flash_type, spinor.id);
	if (flsinfo == NULL) {
		printf("spinor_read_id error\r\n");
		return -1;
	}

#if SPINOR_DEBUG_ENABLE
		spinor_write_sbl(flash_type, 0, 128 * 1024, (u8 *)SRC_OCM_ADDR);
		while(1);
#endif

	if (flsinfo->init != NULL) {
		ret = flsinfo->init(&spinor);
		if (ret < 0)
		{
			printf("%s init error\r\n", flsinfo->name);
			return ret;
		}
	}

	spinor.protocol = SPINOR_1S;
	spinor.sector_size = flsinfo->sector_size;
	spinor.n_sectors = flsinfo->n_sectors;
	spinor.page_size = flsinfo->page_size;
	spinor.read_sr = flsinfo->read_sr;
	spinor.write_sr = flsinfo->write_sr;
	spinor.write_enable = flsinfo->write_en;
	spinor.write_disable = flsinfo->write_ds;
	spinor.block_erase = flsinfo->block_erase;
	spinor.read_data = flsinfo->read_data;
	spinor.write_data = flsinfo->write_data;
	spinor.reset_en = flsinfo->reset_en;
	spinor.reset = flsinfo->reset;
	//current_bus_width = buswidth;
	//current_clock = clk;

	switch (clk) {
	case SPINOR_DEFAULT_CLK:
	default:
		trace(NOR, NOR_DEF_FREQ_INIT);
		break;

	case SPINOR_25M_CLK:
	case SPINOR_50M_CLK:
		trace(NOR, NOR_BOOST_FREQ_INIT);
		break;
	}
#if SPINOR_TEST
	spinor_test(flash_type,2);
	printf("switch single-io mode:\r\n");
	ret = spinor_reset(flash_type);
	if (ret < 0)
	{
		trace(NOR, NOR_RESET_FAIL);
		return ret;
	}
	spinor.flash_type = flash_type;
	spinor.protocol = SPINOR_1S;
	spinor.read_sr = (struct spi_mem_op)SPINOR_READ_SR_DEFAULT;
	spinor.write_sr = (struct spi_mem_op)SPINOR_WRITE_SR_DEFAULT;
	spinor.write_enable = (struct spi_mem_op)SPINOR_WRITE_EN_DEFAULT;
	spinor.write_disable = (struct spi_mem_op)SPINOR_WRITE_DI_DEFAULT;
	spinor.block_erase = (struct spi_mem_op)SPINOR_BLK_ERASE_DEFAULT;
	spinor.read_data = (struct spi_mem_op)SPINOR_READ_DATA_DEFAULT;
	spinor.write_data = (struct spi_mem_op)SPINOR_WRITE_DATA_DEFAULT;
	spinor.reset_en = (struct spi_mem_op)SPINOR_RESET_EN_DEFAULT;
	spinor.reset = (struct spi_mem_op)SPINOR_RESET_DEFAULT;
	spinor_test(flash_type,3);
#endif
	return 0;
}

int spinor_deinit(u32 flash_type)
{
	int ret;
	// reset flash
	ret = spinor_reset(flash_type);
	if (ret < 0)
	{
		trace(NOR, NOR_RESET_FAIL);
		return ret;
	}

	return 0;
}

