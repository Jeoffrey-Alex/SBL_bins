#include "boot.h"
#include "cmn.h"
#include "spinor.h"
#include "hyperflash.h"
#include "dw_spi.h"
#include "timer.h"
#include "trace.h"
#include "printf.h"
#include "board.h"

struct spinor_ctrl_ops hyper_default_ctrl_ops =
	SPINOR_CTRL_OPS(SPINOR_1S,
			SPINOR_READ_REG_OP(0, 1, 0),
			SPINOR_WRITE_REG_OP(0, 1, 0),
			HYPER_BLK_ERASE_OP(0));

struct spinor_data_ops hyper_default_data_ops =
	SPINOR_DATA_OPS(SPINOR_READ_DATA_OP(0, 0, 0),
			HYPER_PROG_LOAD(0, 0, 0));

static struct spinor_data_ops hyperflash_data_ops_octal_dtr =
	SPINOR_DATA_OPS(HYPER_READ_DATA_OP_OCTAL_DTR(0, 0, 0),
			HYPER_PROG_LOAD_OCTAL_DTR(0, 0, 0));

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

#if FLASH_RESET
static void spi_hyper_exit_hyper_mode(u32 flash_type)
{
	spi_hyper_write_enable(flash_type);
	// exit ASO
	spi_hyper_write_short(flash_type, 0x0, 0xF0);
	// enter spi
	spi_hyper_write_enable(flash_type);
	spi_hyper_write_short(flash_type, 0x555, 0xF5);
}
#endif

static int spi_hyper_read_data(u32 flash_type, u32 addr, u32 len, u8 *buf)
{
	struct spi_mem_op op = spinor.data_ops->read_data;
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
	if (current_bus_width[current_flash] == BUS_WIDTH_1)
		return spinor_read(flash_type, addr, len, buf);
	else
		return spi_hyper_read_data(flash_type, addr, len, buf);
}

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

static int spi_hyper_read_id(u32 flash_type, u8 *buf)
{
	if (current_bus_width[current_flash] == BUS_WIDTH_1)
		return spinor_read_id(flash_type, buf);
	else
		return hyper_flash_read_id(flash_type, buf);
}

/* ================================ */
#if 0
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
#endif

static int hyperflash_init_octal_dtr_enable(u32 flash_type)
{
	int ret;

	if (!(spinor_op_is_octal_dtr(&spinor.data_ops->read_data) &&
	 	  spinor_op_is_octal_dtr(&spinor.data_ops->write_data)))
		return 0;

	ret = flash_exec_pre_cmd(flash_type);
	if (ret < 0)
		return ret;

	return nor_get_cover_cmd();
}

#if SPINOR_DEBUG_ENABLE
static void hyperflash_write_sbl(u32 flash_type, u32 addr, u32 len, u8 *buf)
{
	spinor_erase(flash_type, addr, 256 * 1024);
	spinor_write(flash_type, addr, len, buf);
	spinor_read(flash_type, addr, len, (u8 *)DST_OCM_ADDR);

	if (ax_memcmp((void *)DST_OCM_ADDR, (void *)buf, len) == 0)
		printf("hyper write sbl success\r\n");
	else
		printf("spinor write sbl failed\r\n");
}
#endif

int hyper_flash_init(u32 flash_type, u32 clk, u32 buswidth)
{
	int ret;
#if FLASH_RESET
	u8  tx_convert = flash_tx_opcode_byteorder_convert;;
#endif
#if 0
	printf("\r\n\r\n====================\r\n");
	printf("Compilation date: %s\r\n", __DATE__);
	printf("Compilation time: %s\r\n", __TIME__);
	printf("current_bus_width: %d, buswidth: %d\r\n", current_bus_width, buswidth);
#endif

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

	if (get_spi_stat() != 1) {
		spinor.protocol = SPINOR_1S;
		spinor.block_erase_size = 256 * 1024;
		spinor.ctrl_ops = &hyper_default_ctrl_ops;
		spinor.data_ops = &hyper_default_data_ops;

#if FLASH_RESET
		flash_tx_opcode_byteorder_convert = 1;
		spi_hyper_exit_hyper_mode(flash_type);
		flash_tx_opcode_byteorder_convert = tx_convert;
		ret = spinor_reset(flash_type);
		if (ret < 0)
		{
			trace(HYPER, NOR_RESET_FAIL);
			return ret;
		}
#endif
		ret = spi_hyper_read_id(flash_type, spinor.id);
		if (ret < 0) {
			trace(HYPER, NOR_READ_ID_FAIL);
			return ret;
		}

#if SPINOR_DEBUG_ENABLE
		printf("device id: %x %x %x %x %x %x\r\n", spinor.id[0], spinor.id[1], spinor.id[2], spinor.id[3], spinor.id[4], spinor.id[5]);

		printf("write sbl to flash\r\n");
		spi_hw_init(flash_type, 50000000);
		hyperflash_write_sbl(flash_type, 0, 128 * 1024, (u8 *)SRC_OCM_ADDR);
		//hyperflash_write_sbl(flash_type, 256 * 1024, 128 * 1024, (u8 *)SRC_OCM_ADDR);
		while(1);
#endif

#if SPINOR_DEBUG_ENABLE
		printf("device id: %x %x %x %x %x %x\r\n", spinor.id[0], spinor.id[1], spinor.id[2], spinor.id[3], spinor.id[4], spinor.id[5]);

		printf("single sdr test\r\n");
		spinor_test(flash_type, SRC_OCM_ADDR, DST_OCM_ADDR, 0, 0x1000);
		while(1);
#endif

		if (buswidth == BUS_WIDTH_8) {
			spinor.data_ops = &hyperflash_data_ops_octal_dtr;
			ret = hyperflash_init_octal_dtr_enable(flash_type);
			if (ret) {
				trace(HYPER, NOR_OCTAL_EN_FAIL);
				spinor.data_ops = &hyper_default_data_ops;
				return ret;
			}
			trace(HYPER, NOR_OCTAL_EN);
			spinor.protocol = SPINOR_8D;
			//spinor.ctrl_ops = &spinor_ctrl_ops_octal_dtr;
			set_spi_stat(1);
		}
	} else {
		buswidth = BUS_WIDTH_8;
		spinor.protocol = SPINOR_8D;
		spinor.data_ops = &hyperflash_data_ops_octal_dtr;
	}
	current_bus_width[current_flash] = buswidth;
	current_clock[current_flash] = clk;

	switch (clk) {
	case SPINOR_DEFAULT_CLK:
	default:
		trace(HYPER, NOR_DEF_FREQ_INIT);
		break;

	case SPINOR_25M_CLK:
	case SPINOR_50M_CLK:
		trace(HYPER, NOR_BOOST_FREQ_INIT);
		break;
	}

	return 0;
}

