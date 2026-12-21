#include "boot.h"
#include "spi_nor.h"
#include "spi_hyper.h"
#include "dw_spi.h"
#include "timer.h"
#include "trace.h"
#include "printf.h"
#include "board.h"

static int spi_hyper_check_addr(u32 *addr)
{
	if (*addr % 2) {
		return -EINVAL;
	} else {
		*addr = *addr >> 1;
		return 0;
	}
}

static int spi_hyper_check_len(u32 len)
{
	return len % 2 ? -EINVAL : 0;
}

static void spi_hyper_setup_addr(struct spi_mem_op *op, u32 addr)
{
	op->addr.val = SPI_HYPER_ADDR(addr);
	op->cmd.opcode = (op->cmd.opcode & 0xE000) | SPI_HYPER_OP_ADDR(addr);
}

static int spi_hyper_write_common(u32 flash_type, u32 addr, const void *buf, u32 len)
{
	struct spi_mem_op op = SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, SPI_HYPER_OP_WRITE, 8, SPI_MEM_OP_DTR),
					  SPI_MEM_OP_EXT_ADDR(4, 0, 8, SPI_MEM_OP_DTR),
					  SPI_MEM_OP_NO_DUMMY,
					  SPI_MEM_OP_EXT_DATA_OUT(len, buf, 8, SPI_MEM_OP_DTR));
	int ret;

	spi_hyper_setup_addr(&op, addr);
	ret = spi_mem_exec_op(flash_type, &op);
	if (ret) {
		printf("error %d write in addr: 0x%x\n", ret, addr);
		trace(HYPER, NOR_OCTAL_EN_FAIL);
		return ret;
	}
	return 0;
}

static int spi_hyper_write_short(u32 flash_type, u32 addr, u16 data)
{
#if 0
	u8 buf[2];
	buf[0] = (data >> 8) & 0xff;
	buf[1] = data & 0xff;
	return spi_hyper_write_common(flash_type, addr, buf, 2);
#else
	return spi_hyper_write_common(flash_type, addr, &data, 2);
#endif
}

static int spi_hyper_write_enable(u32 flash_type)
{
	int ret = 0;
	ret = spi_hyper_write_short(flash_type, 0x555, 0xAA);
	if (ret)
		return ret;
	return spi_hyper_write_short(flash_type, 0x2AA, 0x55);
}

static int spi_hyper_read_common(u32 flash_type, u32 addr, u8 *buf, u32 len)
{
	struct spi_mem_op op = SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, SPI_HYPER_OP_RDID, 8, SPI_MEM_OP_DTR),
					  SPI_MEM_OP_EXT_ADDR(4, 0, 8, SPI_MEM_OP_DTR),
					  SPI_MEM_OP_DUMMY(30, 8),
					  SPI_MEM_OP_EXT_DATA_IN(len, buf, 8, SPI_MEM_OP_DTR));
	int ret;

	spi_hyper_setup_addr(&op, addr);
	ret = spi_mem_exec_op(flash_type, &op);
	if (ret) {
		printf("error %d read in addr: 0x%x\n", ret, addr);
		return ret;
	}

	return 0;
}


static void spi_hyper_exit_hyper_mode(u32 flash_type)
{
	spi_hyper_write_enable(flash_type);
	// exit ASO
	spi_hyper_write_short(flash_type, 0x0, 0xF0);
	// enter spi
	spi_hyper_write_enable(flash_type);
	spi_hyper_write_short(flash_type, 0x555, 0xF5);
}


static int spi_hyper_read_data(u32 flash_type, u32 addr, u32 len, u8 *buf)
{
	struct spi_mem_op op = spinor.read_data;
	u32 remaining = len;
	u32 to = addr;
	int ret;

	ret = spi_hyper_check_addr(&addr);
	if (ret)
		return ret;

	ret = spi_hyper_check_len(len);
	if (ret)
		return ret;

	op.data.buf.in = buf;

	while (remaining) {
		op.data.nbytes = remaining;
		spi_hyper_setup_addr(&op, to >> 1);
		ret = spi_mem_adjust_op_size(&op);
		if (ret)
			return ret;

		ret = spi_mem_exec_op(flash_type, &op);
		if (ret) {
			trace(HYPER, NOR_READ_DATA_FAIL);
			return ret;
		}

		to += op.data.nbytes;
		remaining -= op.data.nbytes;
		op.data.buf.in += op.data.nbytes;
	}

	return len;
}

int spi_hyper_read(u32 flash_type, u32 addr, u32 len, u8 *buf)
{
		return spi_hyper_read_data(flash_type, addr, len, buf);
}

static int spi_hyper_read_sr(u32 flash_type, u16 *sr)
{
	int ret;

	spi_hyper_write_short(flash_type, 0x555, 0x70);
	ret = spi_hyper_read_common(flash_type, 0x0, (u8 *)sr, 2);
	if (ret) {
		printf("error %d reading SR\n", ret);
		return ret;
	}

	return 0;
}

// for autosar async op
#if 0
static int spi_hyper_ready(u32 flash_type)
{
	int ret;
	u16 sr;

	ret = spi_hyper_read_sr(flash_type, &sr);
	if (ret)
		return ret;

	return (sr & BIT(HYPER_RDYBSY))
		&& !(sr & BIT(PRGERR))
		&& !(sr & BIT(WRBFAB))
		&& !(sr & BIT(SPROTE));
}
#endif

static int spi_hyper_wait_till_ready(u32 flash_type)
{
	unsigned long timeout = 100000; //MAX = 1600ms for 32K blk erase
	u8 sr = 0;
	int ret;

	while (timeout--) {
		ret = spi_hyper_read_sr(flash_type, (u16 *)&sr);
		if (ret < 0)
			return ret;

		if(!(sr & BIT(HYPER_RDYBSY)))
			break;
	}

	if(timeout < 0)
		return -1;

	return 0;
}

static int spi_hyper_is_write_fail(u32 flash_type)
{
	int ret;
	u16 sr;

	ret = spi_hyper_read_sr(flash_type, &sr);
	if (ret)
		return ret;

	return  (sr & BIT(PRGERR)) || (sr & BIT(WRBFAB)) || (sr & BIT(SPROTE));
}

static void spi_hyper_write_reset(u32 flash_type)
{
	spi_hyper_write_enable(flash_type);
	spi_hyper_write_short(flash_type, 0x0, 0xF0);
}

static int spi_hyper_write_data(u32 flash_type, u32 addr, u32 len,
				  const u8 *buf)
{
	int ret;
	u32 wrlen = len;
	u32 wraddr = addr;

	ret = spi_hyper_check_addr(&addr);
	if (ret)
		return ret;

	ret = spi_hyper_check_len(len);
	if (ret)
		 return ret;

	if (len > spinor.page_size) {
		printf("hyper write cxceeding the size limit\n");
		return -1;
	}

	wrlen = wrlen >> 1;
	// write sector addr
	ret = spi_hyper_write_short(flash_type, wraddr, 0x25);
	if (ret)
		goto write_fail;
	// write wrlen(word)
	ret = spi_hyper_write_short(flash_type, wraddr, wrlen - 1);
	if (ret)
		goto write_fail;
	// write data
	while (wrlen) {
		ret = spi_hyper_write_common(flash_type, wraddr, buf, 2);
		if (ret)
			goto write_fail;
		buf += 2;
		wrlen--;
		wraddr++;
	}

	// write data to nor in buffer
	ret = spi_hyper_write_short(flash_type, addr, 0x29);
	if (ret)
		goto write_fail;
	if (spi_hyper_is_write_fail(flash_type))
		goto write_fail;
	return len;
write_fail:
	spi_hyper_write_reset(flash_type);
	return -1;
}

int spi_hyper_write(u32 flash_type, u32 addr, u32 len, u8 *buf)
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

		spi_hyper_write_enable(flash_type);
		ret = spi_hyper_write_data(flash_type, offset, page_remain, buf + i);
		if (ret < 0)
			goto write_err;
		written = ret;

		ret = spi_hyper_wait_till_ready(flash_type);
		if (ret < 0)
			goto write_err;
		i += written;
	}

write_err:
	return ret;
}

static int spi_hyper_erase_sector(u32 flash_type, u32 addr)
{
	int ret;

	ret = spi_hyper_check_addr(&addr);
	if (ret)
		return ret;

	ret = spi_hyper_write_short(flash_type, 0x555, 0x80);
	if (ret)
		return ret;
	spi_hyper_write_enable(flash_type);
	// write sector addr
	ret = spi_hyper_write_short(flash_type, addr, 0x30);

	return ret;
}

int spi_hyper_erase(u32 flash_type, u32 addr, u32 nsec_size)
{
	int ret = 0;

	while (nsec_size > 0) {
		spi_hyper_write_enable(flash_type);

		ret = spi_hyper_erase_sector(flash_type, addr);
		if (ret)
			return ret;

		addr += spinor.sector_size;
		nsec_size -= spinor.sector_size;

		ret = spi_hyper_wait_till_ready(flash_type);
		if (ret)
			return ret;
	}

	return ret;
}
#if 0
static int hyper_flash_read_id(u32 flash_type, u8 *id)
{
	int ret;

	// enter DEVICE ID ASO
	spi_hyper_write_enable(flash_type);
	spi_hyper_write_short(flash_type, 0x555, 0x90);
	ret = spi_hyper_read_common(flash_type, 0x800, id, SPINOR_MAX_ID_LEN);
	// exit ASO
	spi_hyper_write_short(flash_type, 0x0, 0xF0);
	if (ret) {
		printf("error %d reading JEDEC ID\n", ret);
		return ret;
	}

#if 0
	printf("hyper JEDEC id bytes: %02x, %02x, %02x %02x, %02x, %02x\n",
	 id[0], id[1], id[2], id[3], id[4], id[5]);
#endif

	return 0;
}
#endif
const struct flash_info *spi_hyper_read_id(u32 flash_type, u8 *buf)
{
	return spinor_read_id(flash_type, buf);
}

/* ================================ */

static int hyperflash_octal_dtr_enable(u32 flash_type)
{
	int ret;
	struct spi_mem_op op;
	u8 buf[1];

	write_enable(flash_type);

	*buf = SPINOR_REG_CYPRESS_CFR3V_HYPER_EN | SPINOR_REG_CYPRESS_CFR3V_UNISECT;
	op = (struct spi_mem_op)
		SPI_MEM_OP(SPI_MEM_OP_CMD(SPINOR_OP_WR_ANY_REG, 1),
			   SPI_MEM_OP_ADDR(3, SPINOR_REG_CYPRESS_CFR3V, 1),
			   SPI_MEM_OP_NO_DUMMY,
			   SPI_MEM_OP_DATA_OUT(1, buf, 1));
	ret = spi_mem_exec_op(flash_type, &op);
	if (ret) {
		printf("Failed to enable octal DTR mode\n");
		return ret;
	}

	return 0;
}


//s26hs
int s26hs_init(struct spinor_device *spinor)
{
	return hyperflash_octal_dtr_enable(spinor->flash_type);
}

#if 1 //SPINOR_DEBUG_ENABLE
int spi_hyper_test(u32 flash_type)
{
	int ret;
	ret = hyper_flash_init(flash_type, SPINOR_50M_CLK, 4);
	if(ret < 0) {
		return ret;
	}
	u8 buf[1000];
	u8 rdbuf[1000];
	for(int i = 0; i<1000; i++) {
		buf[i] = (u8)(i*3);
		rdbuf[i] = 0x5a;
	}
	ret = spi_hyper_erase(flash_type, 0, 256*1024);
	if(ret < 0) {
		printf("spi_hyper_erase ret = %d ", ret);
		return ret;
	}
    spi_hyper_write(flash_type, 0, 1000, buf);
	if(ret < 0) {
		printf("spi_hyper_write ret = %d ", ret);
		return ret;
	}
	spi_hyper_read(flash_type, 0, 1000, rdbuf);
	if(ret < 0) {
		printf("spi_hyper_read ret = %d ", ret);
		return ret;
	}
	printf("spi_hyper readdata:\r\n");
	for(int i = 0; i<1000; i++)
		printf("%x ", rdbuf[i]);
	printf("\r\nspi_hyper finish!\r\n");
	while(1);
}
#endif


int hyper_flash_init(u32 flash_type, u32 clk, u32 buswidth)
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

	spinor.flash_type = flash_type; //should be nor_flash type
	spinor.protocol = SPINOR_1S;
	spinor.read_sr = (struct spi_mem_op)SPINOR_READ_SR_DEFAULT;
	spinor.write_sr = (struct spi_mem_op)SPINOR_WRITE_SR_DEFAULT;
	spinor.write_enable = (struct spi_mem_op)SPINOR_WRITE_EN_DEFAULT;
	spinor.write_disable = (struct spi_mem_op)SPINOR_WRITE_DI_DEFAULT;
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
	if (flsinfo == NULL)
		return -1;

	if (flsinfo->init != NULL) {
		ret = flsinfo->init(&spinor);
		if (ret < 0)
		{
			printf("%s init error\r\n", flsinfo->name);
			return ret;
		}
	}

	spinor.protocol = SPINOR_8D;
	spinor.sector_size = flsinfo->sector_size;
	spinor.n_sectors = flsinfo->n_sectors;
	spinor.page_size = flsinfo->page_size;
	spinor.read_sr = flsinfo->read_sr;//no use
	spinor.write_sr = flsinfo->write_sr;//no use
	spinor.write_enable = flsinfo->write_en;//no use
	spinor.write_disable = flsinfo->write_ds;//no use
	spinor.block_erase = flsinfo->block_erase;//no use
	spinor.read_data = flsinfo->read_data;
	spinor.write_data = flsinfo->write_data;//no use
	//spinor.reset_en = flsinfo->reset_en; don't need resetcmd in hyperbus mode
	//spinor.reset = flsinfo->reset;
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

	return 0;
}

int hyper_flash_deinit(u32 flash_type)
{
	// reset flash
	spi_hyper_exit_hyper_mode(flash_type);

	return 0;
}

