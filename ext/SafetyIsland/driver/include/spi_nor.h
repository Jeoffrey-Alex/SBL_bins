#ifndef __SPINOR_H__
#define __SPINOR_H__
#include "cmn.h"
#include "spi-mem.h"

/**
 * Standard SPI NOR flash operations
 */
#define SPINOR_READ_REG_OP(opcode, len, buf)			\
			SPI_MEM_OP(SPI_MEM_OP_CMD(opcode, 1),		\
			SPI_MEM_OP_NO_ADDR,							\
			SPI_MEM_OP_NO_DUMMY,						\
			SPI_MEM_OP_DATA_IN(len, buf, 1))

#define SPINOR_WRITE_REG_OP(opcode, len, buf)			\
			SPI_MEM_OP(SPI_MEM_OP_CMD(opcode, 1),		\
			SPI_MEM_OP_NO_ADDR,							\
			SPI_MEM_OP_NO_DUMMY,						\
			SPI_MEM_OP_DATA_OUT(len, buf, 1))

// ID7-ID0
#define SPINOR_READID_OP(buf, len)						\
			SPI_MEM_OP(SPI_MEM_OP_CMD(0x90, 1),			\
			SPI_MEM_OP_ADDR(3, 0x00, 1),				\
			SPI_MEM_OP_NO_DUMMY,						\
			SPI_MEM_OP_DATA_IN(len, buf, 1))

// ID15-ID0
#define SPINOR_RDID_OP(buf, len)						\
			SPI_MEM_OP(SPI_MEM_OP_CMD(0x9f, 1),			\
			SPI_MEM_OP_NO_ADDR,				\
			SPI_MEM_OP_NO_DUMMY,						\
			SPI_MEM_OP_DATA_IN(len, buf, 1))

#define SPINOR_BLK_ERASE_OP(addr)						\
			SPI_MEM_OP(SPI_MEM_OP_CMD(0x20, 1),			\
			SPI_MEM_OP_ADDR(3, addr, 1),				\
			SPI_MEM_OP_NO_DUMMY,						\
			SPI_MEM_OP_NO_DATA)

#define SPINOR_READ_DATA_OP(addr, buf, len)		\
			SPI_MEM_OP(SPI_MEM_OP_CMD(0x03, 1),	\
			SPI_MEM_OP_ADDR(3, addr, 1),				\
			SPI_MEM_OP_DUMMY(0, 1),		\
			SPI_MEM_OP_DATA_IN(len, buf, 1))

#define SPINOR_READ_DATA_OP_X4(addr, buf, len)		\
			SPI_MEM_OP(SPI_MEM_OP_CMD(0x6b, 1),	\
			SPI_MEM_OP_ADDR(3, addr, 1),				\
			SPI_MEM_OP_DUMMY(1, 1),		\
			SPI_MEM_OP_DATA_IN(len, buf, 4))

#define SPINOR_PROG_LOAD(addr, buf, len)			\
			SPI_MEM_OP(SPI_MEM_OP_CMD(0x02, 1),	\
			SPI_MEM_OP_ADDR(3, addr, 1),				\
			SPI_MEM_OP_NO_DUMMY,						\
			SPI_MEM_OP_DATA_OUT(len, buf, 1))

#define SPINOR_PROG_LOAD_X4(addr, buf, len)			\
			SPI_MEM_OP(SPI_MEM_OP_CMD(0x32, 1),	\
			SPI_MEM_OP_ADDR(3, addr, 1),				\
			SPI_MEM_OP_NO_DUMMY,						\
			SPI_MEM_OP_DATA_OUT(len, buf, 4))

#define SPINOR_READ_REG_OP_OCTAL_DTR(opcode, len, val)			\
			SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, opcode, 8, SPI_MEM_OP_DTR),		\
			SPI_MEM_OP_NO_ADDR,							\
			SPI_MEM_OP_NO_DUMMY,						\
			SPI_MEM_OP_EXT_DATA_IN(len, val, 8, SPI_MEM_OP_DTR))

#define SPINOR_WRITE_REG_OP_OCTAL_DTR(opcode, len, buf)			\
			SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, opcode, 8, SPI_MEM_OP_DTR),		\
			SPI_MEM_OP_NO_ADDR,							\
			SPI_MEM_OP_NO_DUMMY,						\
			SPI_MEM_OP_EXT_DATA_OUT(len, buf, 8, SPI_MEM_OP_DTR))

#define SPINOR_BLK_ERASE_OP_OCTAL_DTR(addr)						\
			SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, 0x21de, 8, SPI_MEM_OP_DTR),		\
			SPI_MEM_OP_EXT_ADDR(4, addr, 8, SPI_MEM_OP_DTR),				\
			SPI_MEM_OP_NO_DUMMY,				\
			SPI_MEM_OP_NO_DATA)

#define SPINOR_READ_DATA_OP_OCTAL_DTR(addr, buf, len)		\
			SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, 0xee11, 8, SPI_MEM_OP_DTR),		\
			SPI_MEM_OP_EXT_ADDR(4, addr, 8, SPI_MEM_OP_DTR),				\
			SPI_MEM_OP_EXT_DUMMY(40, 8, SPI_MEM_OP_DTR),		\
			SPI_MEM_OP_EXT_DATA_IN(len, buf, 8, SPI_MEM_OP_DTR))

#define SPINOR_PROG_LOAD_OCTAL_DTR(addr, buf, len)			\
			SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, 0x02fd, 8, SPI_MEM_OP_DTR),		\
			SPI_MEM_OP_EXT_ADDR(4, addr, 8, SPI_MEM_OP_DTR),				\
			SPI_MEM_OP_NO_DUMMY,						\
			SPI_MEM_OP_EXT_DATA_OUT(len, buf, 8, SPI_MEM_OP_DTR))

/* Flash opcodes. */
#define SPINOR_OP_RSTEN			0x66	/* Reset enable */
#define SPINOR_OP_RESET			0x99	/* Reset device */
#define SPINOR_OP_WREN			0x06	/* Write enable */
#define SPINOR_OP_VOLATILE_WRITE	0x50	/* Write Enable for Volatile Status Register */
#define SPINOR_OP_WRDI			0x04	/* Write disable */
#define SPINOR_OP_RDSR			0x05	/* Read status register */
#define SPINOR_OP_WRSR			0x01	/* Write status register 1 byte */

#define SPINOR_OP_READ			0x03	/* Read data bytes (low frequency) */
#define SPINOR_OP_READ_FAST		0x0b	/* Read data bytes (high frequency) */
#define SPINOR_OP_READ_QUAD		0x6b	/* Read data bytes (Quad Output SPI) */
#define SPINOR_OP_PP			0x02	/* Page program (up to 256 bytes) */
#define SPINOR_OP_PP_QUAD		0x32	/* Quad Input page program */

#define SPINOR_OP_BE_4K			0x20	/* Erase 4KiB block */
#define SPINOR_OP_BE_32K		0x52	/* Erase 32KiB block */
#define SPINOR_OP_BE_64K		0xd8	/* Erase 64KiB block */
#define SPINOR_OP_CHIP_ERASE	0xc7	/* Erase whole flash chip */
#define SPINOR_OP_RDID			0x9f	/* Read JEDEC ID */

/* Status Register1 bits. */
#define SR_WIP					BIT(0)	/* Write in progress */
#define SR_WEL					BIT(1)	/* Write enable latch */
#define SR_BP0					BIT(2)	/* Block protect 0 */
#define SR_BP1					BIT(3)	/* Block protect 1 */
#define SR_BP2					BIT(4)	/* Block protect 2 */
#define SR_TB					BIT(5)	/* Top/Bottom protect */
#define SR_SRWD					BIT(7)	/* SR write protect */

/* Used for Macronix and Winbond flashes. */
#define SPINOR_OP_EN4B		0xb7	/* Enter 4-byte mode */
#define SPINOR_OP_EX4B		0xe9	/* Exit 4-byte mode */
#define SPINOR_OP_EN4B			0xb7		/* Enter 4-byte mode */
#define SPINOR_OP_EX4B			0xe9		/* Exit 4-byte mode */
#define SPINOR_OP_RD_CR2		0x71		/* Read configuration register 2 */
#define SPINOR_OP_WR_CR2		0x72		/* Write configuration register 2 */
#define SPINOR_OP_MXIC_DTR_RD		0xee		/* Fast Read opcode in DTR mode */
#define SPINOR_REG_MXIC_CR2_MODE	0x00000000	/* For setting octal DTR mode */
#define SPINOR_REG_MXIC_OPI_DTR_EN	0x2		/* Enable Octal DTR */
#define SPINOR_REG_MXIC_CR2_DC		0x00000300	/* For setting dummy cycles */
#define SPINOR_REG_MXIC_DC_20		0x0		/* Setting dummy cycles to 20 */
#define MXIC_MAX_DC			20		/* Maximum value of dummy cycles */

#define SPINOR_MAX_ID_LEN		6
#define SPINOR_PAGE_SIZE		256
#define SPINOR_ERASE_SIZE		4096

#define SPINOR_DEFAULT_CLK	 	(6000000)
#define SPINOR_25M_CLK 			(25000000)
#define SPINOR_50M_CLK 			(50000000)

#define SPINOR_DEBUG_ENABLE			0
#define SPINOR_TEST					0
/*
 * QE bit may stay in different status register per different vendors
 * so we set the QE status register address in img header(nand_nor_cfg),
 * and only allow to configure quad mode after parsed img header.
 */
#if 0
/* Status Register2 bits. */
#define SPINOR_OP_RDSR2			0x35	/* Read status register 2 */
#define SPINOR_OP_WRSR2			0x31	/* Write status register 2 */
#define SR2_QUAD_EN				BIT(1)
#endif

enum spinor_protocol {
	SPINOR_1S,
	SPINOR_2S,
	SPINOR_4S,
	SPINOR_8S,
	SPINOR_8D,
};
#if 0
struct spinor_ctrl_ops {
	struct {
		struct spi_mem_op read_reg;
		struct spi_mem_op write_reg;
		struct spi_mem_op block_erase;
	} ops;
	const enum spinor_protocol protocol;
};

#define SPINOR_CTRL_OPS(__protocol, __read_reg, \
		__write_reg, __block_erase)	\
	{		\
		.ops = {	\
			.read_reg = __read_reg, \
			.write_reg = __write_reg, \
			.block_erase = __block_erase, \
		},	\
		.protocol = __protocol,		\
	}

struct spinor_data_ops{
	struct spi_mem_op read_data;
	struct spi_mem_op write_data;
};

#define SPINOR_DATA_OPS(__read_data, __write_data) 	\
	{ 	\
		.read_data = __read_data, \
		.write_data = __write_data, \
	}
#endif
struct spinor_device {
	u32 flash_type;
	u32 sector_size;
	u16	n_sectors;
	u16	page_size;
	u8 id[SPINOR_MAX_ID_LEN];
	struct spi_mem_op read_sr;
	struct spi_mem_op write_sr;
	struct spi_mem_op write_enable;
	struct spi_mem_op write_disable;
	struct spi_mem_op block_erase;
	struct spi_mem_op read_data;
	struct spi_mem_op write_data;
	struct spi_mem_op reset_en;
	struct spi_mem_op reset;
	enum spinor_protocol protocol;
};

struct flash_info {
	char		*name;
	/*
	 * This array stores the ID bytes.
	 * The first three bytes are the JEDIC ID.
	 * JEDEC ID zero means "no ID" (mostly older chips).
	 */
	u8		id[SPINOR_MAX_ID_LEN];
	u8		id_len;
	/* The size listed here is what works with SPINOR_OP_SE, which isn't
	 * necessarily called a "sector" by the vendor.
	 */
	u32	    sector_size;
	u16		n_sectors;
	u16		page_size;
	u16		addr_width;
	u32		flags;
	struct spi_mem_op read_sr;
	struct spi_mem_op write_sr;
	struct spi_mem_op write_en;
	struct spi_mem_op write_ds;
	struct spi_mem_op block_erase;
	struct spi_mem_op read_data;
	struct spi_mem_op write_data;
	struct spi_mem_op reset_en;
	struct spi_mem_op reset;
	int (*init)(struct spinor_device *spinor); //flash init: dummyclk, addr mode, io/sdr/ddr mode config
};

extern struct spinor_device spinor;

int spinor_init(u32 flash_type, u32 clk, u32 buswidth);
int spinor_deinit(u32 flash_type);
int spinor_read(u32 flash_type, u32 addr, u32 len, u8 *buf);
const struct flash_info *spinor_read_id(u32 flash_type, u8 *buf);
int spinor_reset(u32 flash_type);
int spinor_unlock_block(u32 flash_type);
//int spinor_op_is_octal_dtr(const struct spi_mem_op *op);
int write_enable(u32 flash_type);
int spinor_erase(u32 flash_type, u32 addr, int nsec_size);
int spinor_write(u32 flash_type, u32 addr, u32 len, const u8 *buf);
#endif
