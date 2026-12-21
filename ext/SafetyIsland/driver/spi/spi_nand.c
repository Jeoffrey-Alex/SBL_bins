#include <stdint.h>
#include "spi_nand.h"
#include "spi_nor.h"
#include "dw_spi.h"
#include "timer.h"
#include "trace.h"
#include "printf.h"
#include "boot.h"
#include "board.h"

struct spinand_device spinand = {.bbt.use = false};

int spinand_oob_len = 1;
int spinand_eraseblock_no;

static struct spinand_ctrl_ops spinand_default_ctrl_ops =
		SPINAND_CTRL_OPS(SPINAND_1S,
			SPINAND_RESET_OP,
			SPINAND_GET_FEATURE_OP(0, NULL),
			SPINAND_SET_FEATURE_OP(0, NULL),
			SPINAND_WR_EN_DIS_OP(1),
			SPINAND_BLK_ERASE_OP(0),
			SPINAND_PAGE_READ_OP(0),
			SPINAND_PROG_EXEC_OP(0));

static struct spinand_data_ops spinand_default_data_ops =
		SPINAND_DATA_OPS(
			SPINAND_PAGE_READ_FROM_CACHE_OP(0, 1, NULL, 0),
			SPINAND_PROG_LOAD(0, NULL, 0),
			SPINAND_PROG_LOAD(0, NULL, 0));

static struct spinand_data_ops spinand_data_ops_quad_sdr =
		SPINAND_DATA_OPS(
			SPINAND_PAGE_READ_FROM_CACHE_X4_OP(0, 1, NULL, 0),
			SPINAND_PROG_LOAD_X4(0, NULL, 0),
			SPINAND_PROG_LOAD_X4(0, NULL, 0));

static struct spinand_ctrl_ops spinand_ctrl_ops_octal_dtr =
		SPINAND_CTRL_OPS(SPINAND_8D,
			SPINAND_RESET_OP_OCTAL_DTR,
			SPINAND_GET_FEATURE_OP_OCTAL_DTR(0, NULL),
			SPINAND_SET_FEATURE_OP_OCTAL_DTR(0, NULL),
			SPINAND_WR_EN_DIS_OP_OCTAL_DTR(1),
			SPINAND_BLK_ERASE_OP_OCTAL_DTR(0),
			SPINAND_PAGE_READ_OP_OCTAL_DTR(0),
			SPINAND_PROG_EXEC_OP_OCTAL_DTR(0));

static struct spinand_data_ops spinand_data_ops_octal_dtr =
		SPINAND_DATA_OPS(
				SPINAND_PAGE_READ_FROM_CACHE_OCTALIO_DTR_OP(0, 24, NULL, 0),
				SPINAND_PROG_LOAD_OCTALIO_DTR(1, 0, NULL, 0),
				SPINAND_PROG_LOAD_OCTALIO_DTR(0, 0, NULL, 0));

static int w35n01jw_init(struct spinand_device *spinand);
static int w25n02kw_init(struct spinand_device *spinand);

const struct nand_info spi_nand_ids[] = {
	{	.name = "W35N01JW", .id = {0xef, 0xdc, 0x21}, .id_len = 3, .sector_size = 256 * 1024, \
		.n_sectors = 512, .page_size = 4096, .oobsize = 128, .planes = 1, .maxBBnum = 10, \
		//.flash = (SECT_4K | SPI_NOR_DUAL_READ | SPI_NOR_QUAD_READ | SPI_NOR_HAS_LOCK | SPI_NOR_HAS_TB),
		.ctrl_ops = &spinand_ctrl_ops_octal_dtr, \
		.data_ops = &spinand_data_ops_octal_dtr, \
		.init = w35n01jw_init,
	},
	{	.name = "W25N02KW", .id = {0xef, 0x60, 0x18}, .id_len = 3, .sector_size = 4 * 1024, \
		.n_sectors = 4096, .page_size = 256, .oobsize = 64, .planes = 1, .maxBBnum = 10, \
		//.flash = (SECT_4K | SPI_NOR_DUAL_READ | SPI_NOR_QUAD_READ | SPI_NOR_HAS_LOCK | SPI_NOR_HAS_TB),
		.ctrl_ops = &spinand_default_ctrl_ops, \
		.data_ops = &spinand_data_ops_quad_sdr, \
		.init = w25n02kw_init,
	},
	{ },
};

static int spinand_read_reg_op(u32 flash_type, u8 reg, u8 *val)
{
	struct spi_mem_op op = spinand.ctrl_ops->ops.get_feature;
	op.data.buf.out = val;
	ax_memset(&op.addr.val, reg, op.addr.nbytes);
	return spi_mem_exec_op(flash_type, &op);
}

static int spinand_write_reg_op(u32 flash_type, u8 reg, u8 val)
{
	struct spi_mem_op op = spinand.ctrl_ops->ops.set_feature;
	op.data.buf.out = &val;
	ax_memset(&op.addr.val, reg, op.addr.nbytes);
	return spi_mem_exec_op(flash_type, &op);
}

static int spinand_read_status(u32 flash_type, u8 *status)
{
	return spinand_read_reg_op(flash_type, REG_STATUS, status);
}

int spinand_upd_cfg(u32 flash_type, u8 mask, u8 val)
{
	int ret;
	u8 cfg;

	ret = spinand_read_reg_op(flash_type, REG_CFG, &cfg);
	if (ret)
		return ret;

	cfg &= ~mask;
	cfg |= val;

	ret = spinand_write_reg_op(flash_type, REG_CFG, cfg);
	if (ret)
		return ret;

	return 0;
}

static int spinand_load_page_op(u32 flash_type, u32 row)
{
	struct spi_mem_op op = spinand.ctrl_ops->ops.page_read;
	op.addr.val = row;
	return spi_mem_exec_op(flash_type, &op);
}


static void spinand_cache_op_adjust_colum(u32 *column)
{
	unsigned int shift;

	if (spinand.planes < 2)
		return;

	/* The plane number is passed in MSB just above the column address */
	shift = fls32(spinand.pagesize) - 1;
	*column |= ((spinand_eraseblock_no % spinand.planes) << shift);
	//info("shift=%d, col=0x%x\r\n", shift, *column);
}

static int spinand_read_from_cache_op(u32 flash_type, u8 *pbuf, u32 column, u32 nbytes)
{
	struct spi_mem_op op = spinand.data_ops->read_cache;
	int ret;

	spinand_cache_op_adjust_colum(&column);
	op.addr.val = column;
	/*
	 * Some controllers are limited in term of max RX data size. In this
	 * case, just repeat the READ_CACHE operation after updating the
	 * column.
	 */
	while (nbytes) {
		op.data.buf.in = pbuf;
		op.data.nbytes = nbytes;
		ret = spi_mem_adjust_op_size(&op);
		if (ret)
			return ret;

		ret = spi_mem_exec_op(flash_type, &op);
		if (ret)
			return ret;

		pbuf += op.data.nbytes;
		nbytes -= op.data.nbytes;
		op.addr.val += op.data.nbytes;
	}

	return 0;
}

static int spinand_wait(u32 flash_type, u8 *s)
{
	u32 status; //fix out-of-bounds memory access, because of read two bytes when used spi-nand 8io mode
	int ret;

	u32 timeout = 10000; //MAX = 600us for page program(with ECC)
	do {
		ret = spinand_read_status(flash_type, (uint8 *)&status);
		if (ret)
			return ret;

		if (!(status & STATUS_BUSY))
			goto out;
	} while (timeout-- > 0);

	/*
	 * Extra read, just in case the STATUS_READY bit has changed
	 * since our last check
	 */
	ret = spinand_read_status(flash_type, (uint8 *)&status);
	if (ret)
		return ret;

out:
	if (s)
		*s = (uint8)status;
	printf("spinand_wait status %x\r\n", status);
	return status & STATUS_BUSY ? -1 : 0;
}

static int spinand_reset_op(u32 flash_type)
{
	struct spi_mem_op op = spinand.ctrl_ops->ops.reset;
	int ret;

	ret = spi_mem_exec_op(flash_type, &op);
	if (ret)
		return ret;
	udelay(1000);

	return spinand_wait(flash_type, NULL);
}

static int spinand_check_ecc_status(u8 status)
{
	switch (status & STATUS_ECC_MASK) {
	case STATUS_ECC_NO_BITFLIPS:
	case STATUS_ECC_HAS_BITFLIPS:
		return 0;

	case STATUS_ECC_UNCOR_ERROR:
		return -1;

	default:
		break;
	}

	return -1;
}

static int spinand_write_enable_op(u32 flash_type)
{
	struct spi_mem_op op = spinand.ctrl_ops->ops.write_enable;
	return spi_mem_exec_op(flash_type, &op);
}

const struct nand_info *spinand_read_id_op(u32 flash_type, u8 *pbuf)
{
	int ret;
	const struct nand_info *flsinfo;
	struct spi_mem_op op = SPINAND_READID_OP(1, pbuf, SPINAND_MAX_ID_LEN);

	ret = spi_mem_exec_op(flash_type, &op);
	if(ret < 0)
	return NULL;
	printf("\r\nLXH:id %02x %02x %02x\r\n", pbuf[0], pbuf[1], pbuf[2]);
	flsinfo = spi_nand_ids;
	for (; flsinfo->name; flsinfo++) {
		if (flsinfo->id_len) {
			if (!ax_memcmp(flsinfo->id, pbuf, flsinfo->id_len))
				return flsinfo;
		}
	}
	return NULL;
}

static int spinand_lock_block(u32 flash_type, u8 lock)
{
	return spinand_write_reg_op(flash_type, REG_BLOCK_LOCK, lock);
}

static int spinand_ecc_enable(u32 flash_type, u8 enable)
{
	return spinand_upd_cfg(flash_type, CFG_ECC_ENABLE, enable ? CFG_ECC_ENABLE : 0);
}

static int spinand_write_to_cache_op(u32 flash_type, u8 *pbuf, u32 column, u32 nbytes)
{
	struct spi_mem_op op = spinand.data_ops->write_cache;
	int ret;

	spinand_cache_op_adjust_colum(&column);
	op.addr.val = column;
	/*
	 * Some controllers are limited in term of max TX data size. In this
	 * case, split the operation into one LOAD CACHE and one or more
	 * LOAD RANDOM CACHE.
	 */
	while (nbytes) {
		op.data.buf.out = pbuf;
		op.data.nbytes = nbytes;

		ret = spi_mem_adjust_op_size(&op);
		if (ret)
			return ret;

		ret = spi_mem_exec_op(flash_type, &op);
		if (ret)
			return ret;

		pbuf += op.data.nbytes;
		nbytes -= op.data.nbytes;
		op.addr.val += op.data.nbytes;
	}

	return 0;
}

static int spinand_program_op(u32 flash_type, u32 row)
{
	struct spi_mem_op op = spinand.ctrl_ops->ops.program_execute;

	op.addr.val = row;
	return spi_mem_exec_op(flash_type, &op);
}

static int spinand_erase_op(u32 flash_type, u32 addr)
{
	unsigned int row = addr >> (fls32(spinand.pagesize) -1);
	struct spi_mem_op op = spinand.ctrl_ops->ops.block_erase;

	op.addr.val = row;
	return spi_mem_exec_op(flash_type, &op);
}

static int spinand_write_page(u32 flash_type, u32 addr, u8 *pbuf, u32 nbytes, u8 oob_op)
{
	u8 status;
	int ret;
	u32 row = addr >> (fls32(spinand.pagesize) -1);
	u32 column = oob_op ? spinand.pagesize : \
		(addr & (spinand.pagesize - 1));

	if (oob_op && nbytes > spinand.oobsize)
		return -1;

	if (!oob_op && (column + nbytes) > spinand.pagesize)
		return -1;

	if (nbytes < (spinand.pagesize + spinand.oobsize)) {
		ret = spinand_load_page_op(flash_type, row);
		if (ret)
			return ret;

		ret = spinand_wait(flash_type, &status);
		if (ret < 0)
			return ret;

		ret = spinand_check_ecc_status(status);
		if (ret < 0)
			return ret;
	}

	ret = spinand_write_enable_op(flash_type);
	if (ret)
		return ret;

	ret = spinand_write_to_cache_op(flash_type, pbuf, column, nbytes);
	if (ret)
		return ret;

	ret = spinand_program_op(flash_type, row);
	if (ret)
		return ret;

	ret = spinand_wait(flash_type, &status);
	if (!ret && (status & STATUS_PROG_FAILED))
		ret = -1;

	return ret;
}

int spinand_write_blk(u32 flash_type, u32 addr, u32 nbytes, char *pbuf)
{
	u32 page_offset, page_remain, i;
	u8 oob_op = 0;
	int ret;

	spinand_eraseblock_no = addr >> (fls32(spinand.erasesize) - 1);
	//write pages within one block
	for (i = 0; i < nbytes; ) {
		u32 offset = addr + i;

		page_offset = offset & (spinand.pagesize - 1);
		/* the size of data remaining on the first page */
		page_remain = (spinand.pagesize - page_offset) < (nbytes - i) ? \
		(spinand.pagesize - page_offset) : (nbytes - i);

		ret = spinand_write_page(flash_type, offset, (u8 *)pbuf + i, page_remain, oob_op);
		if (ret < 0)
			return ret;

		i += page_remain;
	}

	return 0;
}

int spinand_block_markbad(u32 flash_type, u32 addr)
{
	int ret;
	u8 oob_op = 1;
	u8 oob_buf[2];
	addr &= ~(spinand.erasesize - 1);

	for (int i = 0; i < sizeof(oob_buf); i++) {
		oob_buf[i] = 0xaa;
	}

	ret = spinand_write_page(flash_type, addr, oob_buf, spinand_oob_len, oob_op);
	if (ret)
		return ret;

	return 0;
}

static int spinand_read_page(u32 flash_type, u32 addr, u8 *pbuf, u32 nbytes, u8 oob_op)
{
	int ret;
	u8 status;
	u32 row = addr >> (fls32(spinand.pagesize) -1);
	u32 column = oob_op ? spinand.pagesize : \
		(addr & (spinand.pagesize - 1));

	if (oob_op && nbytes > spinand.oobsize)
		return -1;

	if (!oob_op && (column + nbytes) > spinand.pagesize)
		return -1;

	ret = spinand_load_page_op(flash_type, row);
	if (ret)
		return ret;

	ret = spinand_wait(flash_type, &status);
	if (ret < 0)
		return ret;

	ret = spinand_read_from_cache_op(flash_type, pbuf, column, nbytes);
	if (ret)
		return ret;

	return spinand_check_ecc_status(status);
}

int spinand_block_isbad(u32 flash_type, u32 addr)
{
	int ret;
	u8 oob_op = 1;
	u8 oob_buf[512];
	addr &= ~(spinand.erasesize - 1);

	spinand_eraseblock_no = addr >> (fls32(spinand.erasesize) - 1);
	ret = spinand_read_page(flash_type, addr, oob_buf, spinand.oobsize, oob_op);
	if (ret)
		return ret;

	for (int i = 0; i < spinand_oob_len; i++) {
		if(oob_buf[i] != 0xff)
			return 1;
	}

	return 0;
}

int spinand_erase_inner(u32 flash_type, u32 addr)
{
	u8 status;
	int ret;

	ret = spinand_write_enable_op(flash_type);
	if (ret)
		return ret;

	ret = spinand_erase_op(flash_type, addr);
	if (ret)
		return ret;

	ret = spinand_wait(flash_type, &status);
	if (!ret && (status & STATUS_ERASE_FAILED))
		return -1;

	return 0;
}

int spinand_read_blk(u32 flash_type, u32 addr, u32 nbytes, char *pbuf)
{
	u32 page_offset, page_remain, i;
	u8 oob_op = 0;
	int ret;

	spinand_eraseblock_no = addr >> (fls32(spinand.erasesize) - 1);
	//read pages within one block
	for (i = 0; i < nbytes; ) {
		u32 offset = addr + i;

		page_offset = offset & (spinand.pagesize - 1);
		/* the size of data remaining on the first page */
		page_remain = (spinand.pagesize - page_offset) < (nbytes - i) ? \
		(spinand.pagesize - page_offset) : (nbytes - i);

		ret = spinand_read_page(flash_type, offset, (u8 *)pbuf + i, page_remain, oob_op);
		if (ret < 0)
			return ret;

		i += page_remain;
	}

	return 0;
}

int spinand_quad_enable(u32 flash_type, u8 enable)
{
	return spinand_upd_cfg(flash_type, CFG_QUAD_ENABLE, enable ? CFG_QUAD_ENABLE : 0);
}

static int winbond_write_vcr_op(u32 flash_type, u8 reg, u8 val)
{
	int ret;
	struct spi_mem_op op =
		SPI_MEM_OP(SPI_MEM_OP_CMD(0x81, 1),
			   SPI_MEM_OP_ADDR(3, reg, 1),
			   SPI_MEM_OP_NO_DUMMY,
			   SPI_MEM_OP_DATA_OUT(1, &val, 1));

	ret = spinand_write_enable_op(flash_type);
	if (ret)
		return ret;

	ret = spi_mem_exec_op(flash_type, &op);
	if (ret)
		return ret;

	/*
	 * Write VCR operation doesn't set the busy bit in SR, so can't perform
	 * a status poll. Minimum time of 50ns is needed to complete the write.
	 * So, give thrice the minimum required delay.
	 */
	udelay(1000);
	return 0;
}

static int winbond_spinand_octal_dtr_enable(u32 flash_type)
{
	int ret;
	u8 id[SPINAND_MAX_ID_LEN];
	struct spi_mem_op op;

	ret = winbond_write_vcr_op(flash_type, WINBOND_VCR_DUMMY_CLK_ADDR,
				   WINBOND_VCR_DUMMY_CLK_COUNT);
	if (ret)
		return ret;

	ret = winbond_write_vcr_op(flash_type, WINBOND_VCR_IO_MODE_ADDR,
				   WINBOND_VCR_IO_MODE_OCTAL_DTR);
	if (ret)
		return ret;

	/* Read flash ID to make sure the switch was successful. */
	op = (struct spi_mem_op)
		SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, 0x9f9f, 8, SPI_MEM_OP_DTR),
			   SPI_MEM_OP_NO_ADDR,
			   SPI_MEM_OP_EXT_DUMMY(16, 8, SPI_MEM_OP_DTR),
			   SPI_MEM_OP_EXT_DATA_IN(SPINAND_MAX_ID_LEN, id, 8, SPI_MEM_OP_DTR));

	ret = spi_mem_exec_op(flash_type, &op);
	if (ret)
		return ret;
	printf("LXH:ddr id %02x %02x %02x %02x\r\n", id[0], id[1], id[2], id[3]);
	if (ax_memcmp(id, spinand.id, WINBOND_ID_LEN))
		return -EINVAL;

	// printf("oddr enable success\r\n");

	return 0;
}


static int w25n02kw_init(struct spinand_device *spinand)
{
	return spinand_quad_enable(spinand->flash_type, 1);
}

static int w35n01jw_init(struct spinand_device *spinand)
{
	return winbond_spinand_octal_dtr_enable(spinand->flash_type);
}


#if SPINAND_DEBUG_ENABLE
#define SRC_OCM_ADDR 0x200000
#define DST_OCM_ADDR 0x300000
static void spinor_write_sbl(u32 flash_type, u32 addr, u32 len, u8 *buf)
{
	spinand_erase(flash_type, addr, len);
	spinand_write(flash_type, addr, len, buf);
	spinand_read(flash_type, addr, len, (u8 *)DST_OCM_ADDR);

	if (ax_memcmp((void *)DST_OCM_ADDR, (void *)buf, len) == 0)
		printf("spinand write sbl success\r\n");
	else
		printf("spinand write sbl failed\r\n");
}
#endif

int spinand_init_inner(u32 flash_type, u32 clk, u32 buswidth)
{
	int ret;
	const struct nand_info *flsinfo = NULL;

	switch (clk) {
	case SPINAND_DEFAULT_CLK:
	default:
		spi_delay_init(flash_delay_setting[0]);
		break;

	case SPINAND_25M_CLK:
		spi_delay_init(flash_delay_setting[0]);
		break;

	case SPINAND_50M_CLK:
		spi_delay_init(flash_delay_setting[1]);
		break;
	}
	spi_hw_init(flash_type, clk);

	spinand.flash_type = flash_type;
	spinand.protocol = SPINAND_1S;
	spinand.ctrl_ops = &spinand_default_ctrl_ops;
	spinand.data_ops = &spinand_default_data_ops;

	ret = spinand_reset_op(flash_type);
	if (ret) {
		trace(NAND, NAND_RESET_FAIL);
		return ret;
	}

	// 1. match id
	flsinfo = spinand_read_id_op(flash_type, spinand.id);
	if (flsinfo == NULL)
		return -1;

	printf("device id = 0x%x 0x%x 0x%x 0x%x\r\n",
			spinand.id[0], spinand.id[1], spinand.id[2], spinand.id[3]);

	ret = spinand_upd_cfg(flash_type, CFG_OTP_ENABLE, 0);
	if (ret)
		return ret;

	ret = spinand_ecc_enable(flash_type, 1);
	if (ret)
		return ret;

	ret = spinand_lock_block(flash_type, BL_ALL_UNLOCKED);
	if (ret)
		return ret;

#if SPINAND_DEBUG_ENABLE
		spinand_write_sbl(flash_type, 0, 256 * 1024, (u8 *)SRC_OCM_ADDR);
		while(1);
#endif

	if (flsinfo->init != NULL) {
		ret = flsinfo->init(&spinand);
		if (ret < 0)
		{
			printf("%s init error\r\n", flsinfo->name);
			return ret;
		}
	}

	spinand.protocol = SPINAND_8D;
	spinand.ctrl_ops = flsinfo->ctrl_ops;
	spinand.data_ops = flsinfo->data_ops;
	spinand.blocknum = flsinfo->n_sectors;
	spinand.erasesize = flsinfo->sector_size;
	spinand.pagesize = flsinfo->page_size;
	spinand.oobsize = flsinfo->oobsize;
	spinand.planes = flsinfo->planes;
	spinand.maxBBnum = flsinfo->maxBBnum;

	switch (clk) {
	case SPINAND_DEFAULT_CLK:
	default:
		trace(NAND, NAND_DEF_FREQ_INIT);
		break;

	case SPINAND_25M_CLK:
	case SPINAND_50M_CLK:
		trace(NAND, NAND_BOOST_FREQ_INIT);
		break;
	}

	return 0;
}

int spinand_deinit_inner(u32 flash_type)
{
	int ret;
	// reset flash
	ret = spinand_reset_op(flash_type);
	if (ret < 0)
	{
		trace(NOR, NOR_RESET_FAIL);
		return ret;
	}

	return 0;
}
