#ifndef __HYPERFLASH_H__
#define __HYPERFLASH_H__
#include "cmn.h"
#include "spi-mem.h"

#define EINVAL                      22
#define ENOTSUPP                    524

#define RW_OFFSET         7
#define TARGET_OFFSET     6
#define BURST_TYPE_OFFSET 5

#define HYPER_READ        1
#define HYPER_WRITE       0
#define MEMORY_SPACE      0
#define REGISTER_SPACE    1
#define WRAPPED_BURST     0
#define LINEAR_BURST      1

#define HYPER_RDYBSY 7
#define ERASES 6
#define ERSERR 5
#define PRGERR 4
#define WRBFAB 3
#define PROGMS 2
#define SPROTE 1
#define SESTAT 0

#define SPI_HYPER_OP(rw, target_space, burst_type) ((\
		(rw << RW_OFFSET) \
		| (target_space << TARGET_OFFSET) \
		| (burst_type << BURST_TYPE_OFFSET)) << 8)

#define SPI_HYPER_OP_READ SPI_HYPER_OP(HYPER_READ, MEMORY_SPACE, LINEAR_BURST)
#define SPI_HYPER_OP_WRITE SPI_HYPER_OP(HYPER_WRITE, MEMORY_SPACE, LINEAR_BURST)

#define SPI_HYPER_OP_RDID SPI_HYPER_OP(HYPER_READ, MEMORY_SPACE, WRAPPED_BURST)

#define SPI_HYPER_OP_CYPRESS_RD SPI_HYPER_OP_READ
#define SPI_HYPER_OP_CYPRESS_PP SPI_HYPER_OP_WRITE

#define SPI_HYPER_ADDR(addr) ((((addr) >> 3) << 16) | ((addr) & 0x7))
#define SPI_HYPER_OP_ADDR(addr) (((addr) >> 19) & 0x1FFF)

/* For Cypress flash. */
#define SPINOR_OP_WR_ANY_REG			0x71	/* Write any register */
#define SPINOR_REG_CYPRESS_CFR3V		0x00800004
#define SPINOR_REG_CYPRESS_CFR3V_UNISECT	BIT(3) /* Uniform sector mode */
#define SPINOR_REG_CYPRESS_CFR3V_HYPER_EN	BIT(1)

#define HYPER_BLK_ERASE_OP(addr)						\
			SPI_MEM_OP(SPI_MEM_OP_CMD(0xdc, 1),			\
			SPI_MEM_OP_ADDR(4, addr, 1),				\
			SPI_MEM_OP_NO_DUMMY,						\
			SPI_MEM_OP_NO_DATA)

#define HYPER_PROG_LOAD(addr, buf, len)			\
			SPI_MEM_OP(SPI_MEM_OP_CMD(0x12, 1),	\
			SPI_MEM_OP_ADDR(4, addr, 1),				\
			SPI_MEM_OP_NO_DUMMY,						\
			SPI_MEM_OP_DATA_OUT(len, buf, 1))

#define HYPER_READ_DATA_OP_OCTAL_DTR(addr, buf, len)		\
			SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, 0xa000, 8, SPI_MEM_OP_DTR),		\
			SPI_MEM_OP_EXT_ADDR(4, SPI_HYPER_ADDR(addr), 8, SPI_MEM_OP_DTR),				\
			SPI_MEM_OP_EXT_DUMMY(30, 8, SPI_MEM_OP_DTR),		\
			SPI_MEM_OP_EXT_DATA_IN(len, buf, 8, SPI_MEM_OP_DTR))

#define HYPER_PROG_LOAD_OCTAL_DTR(addr, buf, len)			\
			SPI_MEM_OP(SPI_MEM_OP_EXT_CMD(2, 0x0200, 8, SPI_MEM_OP_DTR),		\
			SPI_MEM_OP_EXT_ADDR(4, SPI_HYPER_ADDR(addr), 8, SPI_MEM_OP_DTR),				\
			SPI_MEM_OP_NO_DUMMY,						\
			SPI_MEM_OP_EXT_DATA_OUT(len, buf, 8, SPI_MEM_OP_DTR))


#define SPINOR_READ_SR_DEFAULT		SPINOR_READ_REG_OP(SPINOR_OP_RDSR, 1, 0)
#define SPINOR_WRITE_SR_DEFAULT		SPINOR_WRITE_REG_OP(SPINOR_OP_WRSR, 1, NULL)
#define SPINOR_WRITE_EN_DEFAULT		SPINOR_WRITE_REG_OP(SPINOR_OP_WREN, 0, NULL)
#define SPINOR_WRITE_DI_DEFAULT		SPINOR_WRITE_REG_OP(SPINOR_OP_WRDI, 0, NULL)
#define SPINOR_RESET_EN_DEFAULT		SPINOR_WRITE_REG_OP(SPINOR_OP_RSTEN, 0, NULL)
#define SPINOR_RESET_DEFAULT		SPINOR_WRITE_REG_OP(SPINOR_OP_RESET, 0, NULL)
//#define SPINOR_ERASE_DEFAULT		HYPER_BLK_ERASE_OP(0)
//#define SPINOR_READ_DATA_DEFAULT	SPINOR_READ_DATA_OP(0, 0, 0)
//#define SPINOR_WRITE_DATA_DEFAULT	HYPER_PROG_LOAD(0, 0, 0)
// for s26hs

#define SPINOR_READ_SR_S26HS		SPINOR_READ_SR_DEFAULT
#define SPINOR_WRITE_SR_S26HS		SPINOR_WRITE_SR_DEFAULT
#define SPINOR_WRITE_EN_S26HS		SPINOR_WRITE_EN_DEFAULT
#define SPINOR_WRITE_DI_S26HS 		SPINOR_WRITE_DI_DEFAULT
#define SPINOR_RESET_EN_S26HS		SPINOR_RESET_EN_DEFAULT
#define SPINOR_RESET_S26HS			SPINOR_RESET_DEFAULT
#define SPINOR_BLOCK_ERASE_S26HS	SPINOR_BLK_ERASE_OP(0)
#define SPINOR_READ_DATA_S26HS		HYPER_READ_DATA_OP_OCTAL_DTR(0, 0, 0)
#define SPINOR_WRITE_DATA_S26HS		HYPER_PROG_LOAD_OCTAL_DTR(0, 0, 0)
int s26hs_init(struct spinor_device *spinor);

int hyper_flash_init(u32 flash_type, u32 clk, u32 buswidth);
int hyper_flash_deinit(u32 flash_type);
int spi_hyper_read(u32 flash_type, u32 addr, u32 len, u8 *buf);
int spi_hyper_write(u32 flash_type, u32 addr, u32 len, u8 *buf);
int spi_hyper_erase(u32 flash_type, u32 addr, u32 nsec_size);

#endif
