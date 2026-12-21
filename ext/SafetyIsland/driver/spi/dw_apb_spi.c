#include "cmn.h"
#include "chip_reg.h"
#include "timer.h"
#include "gpio.h"
#include "printf.h"
#include "dw_apb_spi.h"
#ifdef CONFIG_SUPPORT_INTERRUPT
#include "irqchip.h"
#endif

/* DW SPI BASE ADDR */
#define BASE_DW_APB_SPI_M0			0x11011000
#define BASE_DW_APB_SPI_M1			0x610000
#define BASE_DW_APB_SPI_M2			0x611000
#define BASE_DW_APB_SPI_M3			0x612000
#define BASE_DW_APB_SPI_M4			0x703000
#define BASE_DW_APB_SPI_M5			0xe412000
#define BASE_DW_APB_SPI_M6			0x704000
#define BASE_DW_APB_SPI_M7			0xc019000
#define BASE_DW_APB_SPI_S0			0x520000
#define BASE_DW_APB_SPI_S1			0xe40c000

/* Register offsets */
#define DW_APB_SPI_CTRLR0			0x00
#define DW_APB_SPI_CTRLR1			0x04
#define DW_APB_SPI_SSIENR			0x08
#define DW_APB_SPI_MWCR				0x0c
#define DW_APB_SPI_SER				0x10
#define DW_APB_SPI_BAUDR			0x14
#define DW_APB_SPI_TXFTLR			0x18
#define DW_APB_SPI_RXFTLR			0x1c
#define DW_APB_SPI_TXFLR			0x20
#define DW_APB_SPI_RXFLR			0x24
#define DW_APB_SPI_SR				0x28
#define DW_APB_SPI_IMR				0x2c
#define DW_APB_SPI_ISR				0x30
#define DW_APB_SPI_RISR				0x34
#define DW_APB_SPI_TXOICR			0x38
#define DW_APB_SPI_RXOICR			0x3c
#define DW_APB_SPI_RXUICR			0x40
#define DW_APB_SPI_MSTICR			0x44
#define DW_APB_SPI_ICR				0x48
#define DW_APB_SPI_DMACR			0x4c
#define DW_APB_SPI_DMATDLR			0x50
#define DW_APB_SPI_DMARDLR			0x54
#define DW_APB_SPI_IDR				0x58
#define DW_APB_SPI_VERSION			0x5c
#define DW_APB_SPI_DR				0x60

/* Bit fields in CTRLR0 */
/*
 * Only present when SSI_MAX_XFER_SIZE=16. This is the default, and the only
 * option before version 3.23a.
 */
#define CTRLR0_DFS_MASK			GENMASK(3, 0)

#define CTRLR0_FRF_MASK			GENMASK(5, 4)
#define CTRLR0_FRF_MASK_OFFSET	4
#define CTRLR0_FRF_SPI			0x0
#define CTRLR0_FRF_SSP			0x1
#define CTRLR0_FRF_MICROWIRE	0x2
#define CTRLR0_FRF_RESV			0x3

#define CTRLR0_MODE_MASK		GENMASK(7, 6)
#define CTRLR0_MODE_MASK_OFFSET	6
#define CTRLR0_MODE_SCPH		0x1
#define CTRLR0_MODE_SCPOL		0x2

#define CTRLR0_TMOD_MASK		GENMASK(9, 8)
#define CTRLR0_TMOD_MASK_OFFSET	8
#define	CTRLR0_TMOD_TR			0x0		/* xmit & recv */
#define CTRLR0_TMOD_TO			0x1		/* xmit only */
#define CTRLR0_TMOD_RO			0x2		/* recv only */
#define CTRLR0_TMOD_EPROMREAD	0x3		/* eeprom read mode */

#define CTRLR0_SLVOE_OFFSET		10
#define CTRLR0_SRL_OFFSET		11
#define CTRLR0_CFS_MASK			GENMASK(15, 12)

/* Only present when SSI_MAX_XFER_SIZE=32 */
#define CTRLR0_DFS_32_MASK		GENMASK(20, 16)
#define CTRLR0_DFS_32_MASK_OFFSET	16

/* The next field is only present on versions after 4.00a */
#define CTRLR0_SPI_FRF_MASK		GENMASK(22, 21)
#define CTRLR0_SPI_FRF_BYTE		0x0
#define	CTRLR0_SPI_FRF_DUAL		0x1
#define	CTRLR0_SPI_FRF_QUAD		0x2

/* Bit fields in SR, 7 bits */
#define SR_MASK					GENMASK(6, 0)	/* cover 7 bits */
#define SR_BUSY					BIT(0)
#define SR_TF_NOT_FULL			BIT(1)
#define SR_TF_EMPT				BIT(2)
#define SR_RF_NOT_EMPT			BIT(3)
#define SR_RF_FULL				BIT(4)
#define SR_TX_ERR				BIT(5)
#define SR_DCOL					BIT(6)

/* Bit fields in ISR, IMR, RISR, 7 bits */
#define DW_APB_SPI_INT_MASK     GENMASK(5, 0)
#define DW_APB_SPI_INT_TXEI     BIT(0)
#define DW_APB_SPI_INT_TXOI     BIT(1)
#define DW_APB_SPI_INT_RXUI     BIT(2)
#define DW_APB_SPI_INT_RXOI     BIT(3)
#define DW_APB_SPI_INT_RXFI     BIT(4)
#define DW_APB_SPI_INT_MSTI     BIT(5)

enum dw_apb_spi_hw_idx {
	E_DW_APB_SPI_M0 = 0,
	E_DW_APB_SPI_M1,
	E_DW_APB_SPI_M2,
	E_DW_APB_SPI_M3,
	E_DW_APB_SPI_M4,
	E_DW_APB_SPI_M5,
	E_DW_APB_SPI_M6,
	E_DW_APB_SPI_M7,
	E_DW_APB_SPI_S0,
	E_DW_APB_SPI_S1,
	E_DW_APB_SPI_MAX,
};

struct dw_apb_spi_priv {
	u32 regs;
	unsigned long bus_clk_rate;
	unsigned int freq;		/* Default frequency */
	unsigned int mode;
#ifndef CONFIG_SUPPORT_INTERRUPT
	unsigned int timeout_us; /* one word transfer time in us */
#endif

	const void *tx;
	const void *tx_end;
	void *rx;
	void *rx_end;
#ifdef CONFIG_SUPPORT_INTERRUPT
	void (*transfer_cb)(u8 transfer_okay);
	u32 irq;
	u32 main_domain;
#endif
	u32 fifo_len;			/* depth of the FIFO buffer */
	u32 max_xfer;			/* Maximum transfer size (in bits) */

	int bits_per_word;
	int len;
	u32 cs_gpio_num;		/* chip select pin */
	u8 tmode;				/* TR/TO/RO/EEPROM */
	u8 type;				/* SPI/SSP/MicroWire */
	u8 loopback;			/* loopback for test */
	u8 is_slv;				/* if is spi-slave */
};

static struct dw_apb_spi_priv g_dw_apb_spi_priv[E_DW_APB_SPI_MAX];
#ifdef CONFIG_SUPPORT_INTERRUPT
static u8 g_main_domain_spi_irq_en = 0;
#endif

static inline struct dw_apb_spi_priv* dw_apb_spi_get_priv(u32 spi_base)
{
	struct dw_apb_spi_priv *priv;
	switch (spi_base) {
	case BASE_DW_APB_SPI_M0:
		priv = &g_dw_apb_spi_priv[E_DW_APB_SPI_M0];
		break;
	case BASE_DW_APB_SPI_M1:
		priv = &g_dw_apb_spi_priv[E_DW_APB_SPI_M1];
		break;
	case BASE_DW_APB_SPI_M2:
		priv = &g_dw_apb_spi_priv[E_DW_APB_SPI_M2];
		break;
	case BASE_DW_APB_SPI_M3:
		priv = &g_dw_apb_spi_priv[E_DW_APB_SPI_M3];
		break;
	case BASE_DW_APB_SPI_M4:
		priv = &g_dw_apb_spi_priv[E_DW_APB_SPI_M4];
		break;
	case BASE_DW_APB_SPI_M5:
		priv = &g_dw_apb_spi_priv[E_DW_APB_SPI_M5];
		break;
	case BASE_DW_APB_SPI_M6:
		priv = &g_dw_apb_spi_priv[E_DW_APB_SPI_M6];
		break;
	case BASE_DW_APB_SPI_M7:
		priv = &g_dw_apb_spi_priv[E_DW_APB_SPI_M7];
		break;
	case BASE_DW_APB_SPI_S0:
		priv = &g_dw_apb_spi_priv[E_DW_APB_SPI_S0];
		break;
	case BASE_DW_APB_SPI_S1:
		priv = &g_dw_apb_spi_priv[E_DW_APB_SPI_S1];
		break;
	default:
		printf("dw_apb_spi_get_priv failed: invalid spi_base\n");
		return NULL;
		break;
	}
	return priv;
}

static inline int dw_apb_spi_clk_enable(u32 spi_base)
{
	/* spi clock gate enable / reset ctrl*/
	switch (spi_base) {
	case BASE_DW_APB_SPI_M0:
		writel(BIT(7) | BIT(6), SEN_CK_RST_CFG_CLK_G_EB_0_SET);
		writel(BIT(7) | BIT(6), SEN_CK_RST_CFG_SW_RST_0_CLR);
		break;
	case BASE_DW_APB_SPI_M1:
		writel(BIT(7) | BIT(6), SAFETY_WRAP_CLK_G_EB_1_SET);
		writel(BIT(17) | BIT(16), SAFETY_WRAP_SW_RST_1_CLR);
		break;
	case BASE_DW_APB_SPI_M2:
		writel(BIT(9) | BIT(8), SAFETY_WRAP_CLK_G_EB_1_SET);
		writel(BIT(19) | BIT(18), SAFETY_WRAP_SW_RST_1_CLR);
		break;
	case BASE_DW_APB_SPI_M3:
		writel(BIT(11) | BIT(10), SAFETY_WRAP_CLK_G_EB_1_SET);
		writel(BIT(21) | BIT(20), SAFETY_WRAP_SW_RST_1_CLR);
		break;
	case BASE_DW_APB_SPI_M4:
		writel(BIT(13) | BIT(12), SAFETY_WRAP_CLK_G_EB_1_SET);
		writel(BIT(23) | BIT(22), SAFETY_WRAP_SW_RST_1_CLR);
		break;
	case BASE_DW_APB_SPI_M5:
		writel(BIT(28) | BIT(27), PERIPH_SYS_CK_RST_CLK_G_EB_0_SET);
		writel(BIT(30) | BIT(29), PERIPH_SYS_CK_RST_SW_RST_0_CLR);
		break;
	case BASE_DW_APB_SPI_M6:
		writel(BIT(15) | BIT(14), SAFETY_WRAP_CLK_G_EB_1_SET);
		writel(BIT(25) | BIT(24), SAFETY_WRAP_SW_RST_1_CLR);
		break;
	case BASE_DW_APB_SPI_M7:
		writel(BIT(8) | BIT(7), FLASH_SYS_CK_RST_G_EB_SET);
		writel(BIT(9) | BIT(8), FLASH_SYS_CK_RST_SW_RST0_CLR);
		break;
	case BASE_DW_APB_SPI_S0:
		writel(BIT(1) | BIT(0), SAFETY_WRAP_CLK_G_EB_0_SET);
		writel(BIT(10) | BIT(9), SAFETY_WRAP_SW_RST_0_CLR);
		break;
	case BASE_DW_APB_SPI_S1:
		writel(BIT(1) | BIT(0), PERIPH_SYS_CK_RST_CLK_G_EB_0_SET);
		writel(BIT(1) | BIT(0), PERIPH_SYS_CK_RST_SW_RST_0_CLR);
		break;
	default:
		printf("dw_apb_spi_test failed: invalid spi_base\n");
		return -1;
		break;
	}

	return 0;
}

static inline int dw_apb_spi_clk_disable(u32 spi_base)
{
	/* spi clock gate disabled / reset ctrl*/
	switch (spi_base) {
	case BASE_DW_APB_SPI_M0:
		writel(BIT(7) | BIT(6), SEN_CK_RST_CFG_CLK_G_EB_0_CLR);
		writel(BIT(7) | BIT(6), SEN_CK_RST_CFG_SW_RST_0_SET);
		break;
	case BASE_DW_APB_SPI_M1:
		writel(BIT(7) | BIT(6), SAFETY_WRAP_CLK_G_EB_1_CLR);
		writel(BIT(17) | BIT(16), SAFETY_WRAP_SW_RST_1_SET);
		break;
	case BASE_DW_APB_SPI_M2:
		writel(BIT(9) | BIT(8), SAFETY_WRAP_CLK_G_EB_1_CLR);
		writel(BIT(19) | BIT(18), SAFETY_WRAP_SW_RST_1_SET);
		break;
	case BASE_DW_APB_SPI_M3:
		writel(BIT(11) | BIT(10), SAFETY_WRAP_CLK_G_EB_1_CLR);
		writel(BIT(21) | BIT(20), SAFETY_WRAP_SW_RST_1_SET);
		break;
	case BASE_DW_APB_SPI_M4:
		writel(BIT(13) | BIT(12), SAFETY_WRAP_CLK_G_EB_1_CLR);
		writel(BIT(23) | BIT(22), SAFETY_WRAP_SW_RST_1_SET);
		break;
	case BASE_DW_APB_SPI_M5:
		writel(BIT(28) | BIT(27), PERIPH_SYS_CK_RST_CLK_G_EB_0_CLR);
		writel(BIT(30) | BIT(29), PERIPH_SYS_CK_RST_SW_RST_0_SET);
		break;
	case BASE_DW_APB_SPI_M6:
		writel(BIT(15) | BIT(14), SAFETY_WRAP_CLK_G_EB_1_CLR);
		writel(BIT(25) | BIT(24), SAFETY_WRAP_SW_RST_1_SET);
		break;
	case BASE_DW_APB_SPI_M7:
		writel(BIT(8) | BIT(7), FLASH_SYS_CK_RST_G_EB_CLR);
		writel(BIT(9) | BIT(8), FLASH_SYS_CK_RST_SW_RST0_SET);
		break;
	case BASE_DW_APB_SPI_S0:
		writel(BIT(1) | BIT(0), SAFETY_WRAP_CLK_G_EB_0_CLR);
		writel(BIT(10) | BIT(9), SAFETY_WRAP_SW_RST_0_SET);
		break;
	case BASE_DW_APB_SPI_S1:
		writel(BIT(1) | BIT(0), PERIPH_SYS_CK_RST_CLK_G_EB_0_CLR);
		writel(BIT(1) | BIT(0), PERIPH_SYS_CK_RST_SW_RST_0_SET);
		break;
	default:
		printf("dw_apb_spi_deinit failed: invalid spi_base\n");
		return -1;
		break;
	}

	return 0;
}

static inline u32 dw_read(struct dw_apb_spi_priv *priv, u32 offset)
{
	return readl(priv->regs + offset);
}

static inline void dw_write(struct dw_apb_spi_priv *priv, u32 offset, u32 val)
{
	writel(val, priv->regs + offset);
}

#ifdef CONFIG_SUPPORT_INTERRUPT
/* Disable IRQ bits */
static inline void dw_apb_spi_mask_intr(struct dw_apb_spi_priv *priv, u32 mask)
{
    u32 new_mask;

    new_mask = dw_read(priv, DW_APB_SPI_IMR) & ~mask;
    dw_write(priv, DW_APB_SPI_IMR, new_mask);
}

/* Enable IRQ bits */
static inline void dw_apb_spi_umask_intr(struct dw_apb_spi_priv *priv, u32 mask)
{
    u32 new_mask;

    new_mask = dw_read(priv, DW_APB_SPI_IMR) | mask;
    dw_write(priv, DW_APB_SPI_IMR, new_mask);
}
#endif

static inline u32 dw_apb_spi_dw32_update_cr0(struct dw_apb_spi_priv *priv)
{
	return ((priv->bits_per_word - 1) << CTRLR0_DFS_32_MASK_OFFSET)
	     | (priv->type << CTRLR0_FRF_MASK_OFFSET)
	     | (priv->mode << CTRLR0_MODE_MASK_OFFSET)
	     | (priv->loopback << CTRLR0_SRL_OFFSET)
	     | (priv->tmode << CTRLR0_TMOD_MASK_OFFSET);
}

/* Restart the controller, disable all interrupts, clean rx fifo */
static inline void dw_apb_spi_hw_init(struct dw_apb_spi_priv *priv)
{
	dw_write(priv, DW_APB_SPI_SSIENR, 0);
	dw_write(priv, DW_APB_SPI_IMR, 0);
	dw_write(priv, DW_APB_SPI_SSIENR, 1);

	/*
	 * Try to detect the FIFO depth if not set by interface driver,
	 * the depth could be from 2 to 256 from HW spec
	 */
	if (!priv->fifo_len) {
		u32 fifo;

		for (fifo = 1; fifo < 256; fifo++) {
			dw_write(priv, DW_APB_SPI_TXFTLR, fifo);
			if (fifo != dw_read(priv, DW_APB_SPI_TXFTLR))
				break;
		}

		priv->fifo_len = (fifo == 1) ? 0 : fifo;
		dw_write(priv, DW_APB_SPI_TXFTLR, 0);
	}
}

/* Return the max entries we can fill into tx fifo */
static inline u32 dw_apb_spi_get_txmax(struct dw_apb_spi_priv *priv)
{
	u32 min_val;
	u32 tx_left, tx_room, rxtx_gap;

	tx_left = (priv->tx_end - priv->tx) / (priv->bits_per_word >> 3);
	tx_room = priv->fifo_len - dw_read(priv, DW_APB_SPI_TXFLR);

	/*
	 * Another concern is about the tx/rx mismatch, we
	 * thought about using (priv->fifo_len - rxflr - txflr) as
	 * one maximum value for tx, but it doesn't cover the
	 * data which is out of tx/rx fifo and inside the
	 * shift registers. So a control from sw point of
	 * view is taken.
	 */
	rxtx_gap = ((priv->rx_end - priv->rx) - (priv->tx_end - priv->tx)) /
		(priv->bits_per_word >> 3);

	min_val = min_t(u32, tx_left, tx_room);
	return min_t(u32, min_val, (u32)(priv->fifo_len - rxtx_gap));
}

/* Return the max entries we should read out of rx fifo */
static inline u32 dw_apb_spi_get_rxmax(struct dw_apb_spi_priv *priv)
{
	u32 rx_left = (priv->rx_end - priv->rx) / (priv->bits_per_word >> 3);

	return min_t(u32, rx_left, dw_read(priv, DW_APB_SPI_RXFLR));
}

static inline void dw_apb_spi_writer(struct dw_apb_spi_priv *priv)
{
	u32 max = dw_apb_spi_get_txmax(priv);
	u32 txw = 0xFFFFFFFF;

	while (max--) {
		/* Set the tx word if the transfer's original "tx" is not null */
		if (priv->tx_end - priv->tx) {
			if (priv->bits_per_word == 8)
				txw = *(u8 *)(priv->tx);
			else
				txw = *(u16 *)(priv->tx);
		}
		dw_write(priv, DW_APB_SPI_DR, txw);
		priv->tx += priv->bits_per_word >> 3;
	}
}

static inline void dw_apb_spi_reader(struct dw_apb_spi_priv *priv)
{
	u32 max = dw_apb_spi_get_rxmax(priv);
	u16 rxw;

	while (max--) {
		rxw = dw_read(priv, DW_APB_SPI_DR);

		/* Care about rx if the transfer's original "rx" is not null */
		if (priv->rx_end - priv->rx) {
			if (priv->bits_per_word == 8)
				*(u8 *)(priv->rx) = rxw;
			else
				*(u16 *)(priv->rx) = rxw;
		}
		priv->rx += priv->bits_per_word >> 3;
	}
}

static inline int dw_apb_spi_poll_transfer(struct dw_apb_spi_priv *priv)
{
	do {
		dw_apb_spi_writer(priv);
		dw_apb_spi_reader(priv);
	} while (priv->rx_end > priv->rx);

	return 0;
}

#ifdef CONFIG_SUPPORT_INTERRUPT
static int dw_apb_spi_check_status(struct dw_apb_spi_priv *priv, u8 raw)
{
	u32 irq_status;
	int ret = 0;

	if (raw == 1) {
		irq_status = dw_read(priv, DW_APB_SPI_RISR);
	} else {
		irq_status = dw_read(priv, DW_APB_SPI_ISR);
	}

	if (irq_status & DW_APB_SPI_INT_RXOI) {
		printf("spi transfer RX FIFO overflow detected\n");
		ret = -EIO;
	}

	if (irq_status & DW_APB_SPI_INT_RXUI) {
		printf("spi transfer RX FIFO underflow detected\n");
		ret = -EIO;
	}

	if (irq_status & DW_APB_SPI_INT_TXOI) {
		printf("spi transfer TX FIFO overflow detected\n");
		ret = -EIO;
	}

	/* Generically handle the erroneous situation */
	if (0 != ret) {
		/* dw_apb_spi_reset_chip(dws); */
		dw_write(priv, DW_APB_SPI_SSIENR, 0);	/* disable spi */
		dw_apb_spi_mask_intr(priv, 0xff);		/* mask all irq */
		dw_read(priv, DW_APB_SPI_ICR);
		dw_write(priv, DW_APB_SPI_SER, 0);
	}

	return ret;
}

static void dw_apb_spi_irq_handle(void *data)
{
	u32 val, remain_len;
	struct dw_apb_spi_priv *priv = (struct dw_apb_spi_priv*)data;
	if (priv->main_domain == 1) {
		/* read top-glb reg */
		val = readl(TOP_SYS_GLB_CPU_BASE + TOP_SYS_GLB_INT_STA_SPI_MERGE);
		if (0 != (val & BIT(0))) {
			priv = &g_dw_apb_spi_priv[E_DW_APB_SPI_M0];
		} else if (0 != (val & BIT(1))) {
			priv = &g_dw_apb_spi_priv[E_DW_APB_SPI_S1];
		} else if (0 != (val & BIT(2))) {
			priv = &g_dw_apb_spi_priv[E_DW_APB_SPI_M5];
		} else if (0 != (val & BIT(3))) {
			priv = &g_dw_apb_spi_priv[E_DW_APB_SPI_M7];
		} else {
			return;
		}
	}
	val = dw_read(priv, DW_APB_SPI_ISR);
	if ((val & DW_APB_SPI_INT_MASK) == 0) {
		return;
	}
	if (0 != dw_apb_spi_check_status(priv, 0)) {
		if (priv->transfer_cb) {
			/* transfer failed, callback report to user */
			priv->transfer_cb(0);
		}
		return;
	}

	dw_apb_spi_reader(priv);
	if (priv->rx_end > priv->rx) {
		remain_len = priv->rx_end - priv->rx;
		if (remain_len <= dw_read(priv, DW_APB_SPI_RXFTLR)) {
			dw_write(priv, DW_APB_SPI_RXFTLR, remain_len - 1);
		}
	} else {
		/* trnasfer over */
		dw_apb_spi_mask_intr(priv, 0xff);		/* mask all irq */
		if (priv->transfer_cb) {
			/* transfer over, callback report to user */
			priv->transfer_cb(1);
		}
	}

	if (val & DW_APB_SPI_INT_TXEI) {
		dw_apb_spi_writer(priv);
		if (priv->tx_end <= priv->tx) {
			dw_apb_spi_mask_intr(priv, DW_APB_SPI_INT_TXEI);		/* mask txei irq */
		}
	}
}

static void dw_apb_spi_irq_setup(struct dw_apb_spi_priv *priv)
{
	u16 level;
	u32 imask;

	/*
	 * Originally Tx and Rx data lengths match. Rx FIFO Threshold level
	 * will be adjusted at the final stage of the IRQ-based SPI transfer
	 * execution so not to lose the leftover of the incoming data.
	*/
	level = min_t(unsigned int, priv->fifo_len / 2, priv->len);
	dw_write(priv, DW_APB_SPI_TXFTLR, level);
	dw_write(priv, DW_APB_SPI_RXFTLR, level - 1);

	imask = DW_APB_SPI_INT_TXEI | DW_APB_SPI_INT_TXOI |
		DW_APB_SPI_INT_RXUI | DW_APB_SPI_INT_RXOI | DW_APB_SPI_INT_RXFI;
	dw_apb_spi_umask_intr(priv, imask);
}
#endif

int dw_apb_spi_slave_abort(u32 spi_base)
{
	struct dw_apb_spi_priv *priv;
	if (spi_base != BASE_DW_APB_SPI_S0 || spi_base != BASE_DW_APB_SPI_S1) {
		printf("dw_apb_spi_slave_abort failed: spi_base is not slave\n");
		return -1;
	}

	priv = dw_apb_spi_get_priv(spi_base);
	if (priv == NULL) {
		printf("dw_apb_spi_slave_abort get priv failed\n");
		return -1;
	}

	/* dw_apb_spi_reset_chip(dws); */
	dw_write(priv, DW_APB_SPI_SSIENR, 0);	/* disable spi */
#ifdef CONFIG_SUPPORT_INTERRUPT
	dw_apb_spi_mask_intr(priv, 0xff);		/* mask all irq */
#endif
	dw_read(priv, DW_APB_SPI_ICR);
	dw_write(priv, DW_APB_SPI_SER, 0);
	return 0;
}

int dw_apb_spi_xfer(u32 spi_base, struct spi_transfer_info *ts_info)
{
	struct dw_apb_spi_priv *priv;
	const u8 *tx;
	u8 *rx;
	int ret = 0;
	u32 reg_cr0 = 0;
#ifndef CONFIG_SUPPORT_INTERRUPT
	u32 reg_sr = 0;
	u32 start;
#endif

	if (ts_info == NULL || ts_info->tx_buf == NULL || ts_info->rx_buf == NULL) {
		printf("dw_apb_spi_xfer error: transfer info is NULL.\n");
		return -1;
	}
#ifdef CONFIG_SUPPORT_INTERRUPT
	if (ts_info->spi_transfer_cb == NULL) {
		printf("dw_apb_spi_xfer error: transfer callback is NULL when use irq-mode.\n");
		return -1;
	}
#endif

	priv = dw_apb_spi_get_priv(spi_base);
	if (priv == NULL) {
		printf("dw_apb_spi_xfer get priv failed\n");
		return -1;
	}

	tx = ts_info->tx_buf;
	rx = ts_info->rx_buf;

#ifndef CONFIG_SUPPORT_INTERRUPT
	priv->timeout_us = (u32)(1E6 / priv->freq * priv->bits_per_word); /* one word transfer time in us */
	if (priv->timeout_us == 0) {
		priv->timeout_us = 1;
	}
#endif

	if (priv->is_slv != 1) {
		/* Start the transaction if necessary. */
		gpio_set_value(priv->cs_gpio_num, 0);
	}

	if (rx && tx) {
		priv->tmode = CTRLR0_TMOD_TR;
	} else if (rx) {
		priv->tmode = CTRLR0_TMOD_RO;
	} else {
		/*
		 * In transmit only mode (CTRL0_TMOD_TO) input FIFO never gets
		 * any data which breaks our logic in dw_apb_spi_poll_transfer() above.
		 */
		priv->tmode = CTRLR0_TMOD_TR;
	}

	priv->len = ts_info->length;
	priv->tx = (void *)tx;
	priv->tx_end = priv->tx + priv->len;
	priv->rx = rx;
	priv->rx_end = priv->rx + priv->len;

	/* Disable controller before writing control registers */
	dw_write(priv, DW_APB_SPI_SSIENR, 0);

	reg_cr0 = dw_apb_spi_dw32_update_cr0(priv);
	/* printf("dw_apb_spi_xfer:reg_cr0=%08x rx=%p tx=%p len=%d [bytes]\n", reg_cr0, rx, tx, priv->len); */
	/* Reprogram reg_cr0 only if changed */
	if (dw_read(priv, DW_APB_SPI_CTRLR0) != reg_cr0)
		dw_write(priv, DW_APB_SPI_CTRLR0, reg_cr0);

#ifdef CONFIG_SUPPORT_INTERRUPT
	priv->transfer_cb = ts_info->spi_transfer_cb;
	/* Disable all IRQ */
	dw_apb_spi_mask_intr(priv, 0xff);
#endif
	/*
	 * Configure the desired SS (slave select 0...3) in the controller
	 * The DW SPI controller will activate and deactivate this CS
	 * automatically. So no cs_activate() etc is needed in this driver.
	 */
	if (priv->is_slv != 1) {
		dw_write(priv, DW_APB_SPI_SER, 0x01);
	}

	/* Enable controller after writing control registers */
	dw_write(priv, DW_APB_SPI_SSIENR, 1);

#ifdef CONFIG_SUPPORT_INTERRUPT
	/* setup irq */
	dw_apb_spi_irq_setup(priv);
#else
	/* Start transfer in a polling loop */
	ret = dw_apb_spi_poll_transfer(priv);

	/*
	 * Wait for current transmit operation to complete.
	 * Otherwise if some data still exists in Tx FIFO it can be
	 * silently flushed, i.e. dropped on disabling of the controller,
	 * which happens when writing 0 to DW_APB_SPI_SSIENR which happens
	 * in the beginning of new transfer.
	 */
	start = getCurrTime(USEC);
	while(getCurrTime(USEC) - start <= priv->timeout_us * 32) {
		reg_sr = dw_read(priv, DW_APB_SPI_SR);
		if((reg_sr & SR_TF_EMPT) && !(reg_sr & SR_BUSY)) {
			break;
		}
	}
	if (getCurrTime(USEC) - start > priv->timeout_us * 32) {
		ret = -1;
		printf("spi_xfer failed: timeout.\n");
	}
#endif

	if (priv->is_slv != 1) {
		/* Stop the transaction if necessary */
		gpio_set_value(priv->cs_gpio_num, 1);
	}

	return ret;
}

int dw_apb_spi_set_speed(u32 spi_base, u32 speed_hz)
{
	u16 clk_div;
	struct dw_apb_spi_priv *priv;

	priv = dw_apb_spi_get_priv(spi_base);
	if (priv == NULL) {
		printf("dw_apb_spi_set_speed get priv failed\n");
		return -1;
	}

	if (speed_hz > priv->freq)
		speed_hz = priv->freq;

	/* Disable controller before writing control registers */
	dw_write(priv, DW_APB_SPI_SSIENR, 0);

	/* clk_div doesn't support odd number */
	clk_div = priv->bus_clk_rate / speed_hz;
	clk_div = (clk_div + 1) & 0xfffe;

	if (clk_div < 2) {
        clk_div = 2;
        // printf("Warning: Divider too small (%u), using minimum divider 2\n", clk_div);
    } else if (clk_div > 40) {
        clk_div = 40;
        // printf("Warning: Divider too large (%u), using safe frequency 5MHz (divider=40)\n", clk_div);
    }
	dw_write(priv, DW_APB_SPI_BAUDR, clk_div);

	/* Enable controller after writing control registers */
	dw_write(priv, DW_APB_SPI_SSIENR, 1);

	priv->freq = speed_hz;
	/* printf("dw_apb_spi_set_speed: speed_hz=%d clk_div=%d\n", priv->freq, clk_div); */

	return 0;
}

int dw_apb_spi_set_mode(u32 spi_base, u32 mode, u32 bits_per_word)
{
	struct dw_apb_spi_priv *priv;
	u32 reg_cr0 = 0;

	if (bits_per_word != 8 && bits_per_word != 16 && bits_per_word != 32) {
		printf("dw_apb_spi_set_mode bits_per_word error:Non byte aligned SPI transfer.\n");
		return -1;
	}
	if (mode > 3) {
		printf("dw_apb_spi_set_mode mode error: spi mode is 0~3.\n");
		return -1;
	}

	priv = dw_apb_spi_get_priv(spi_base);
	if (priv == NULL) {
		printf("dw_apb_spi_set_mode get priv failed\n");
		return -1;
	}

	dw_write(priv, DW_APB_SPI_SSIENR, 0);
	reg_cr0 = dw_read(priv, DW_APB_SPI_CTRLR0);
	reg_cr0 &= ~(CTRLR0_MODE_MASK);
	reg_cr0 |= (mode << CTRLR0_MODE_MASK_OFFSET);
	reg_cr0 |= ((bits_per_word - 1) << CTRLR0_DFS_32_MASK_OFFSET);
	priv->mode = mode;
	priv->bits_per_word = bits_per_word;

	dw_write(priv, DW_APB_SPI_CTRLR0, reg_cr0);
	dw_write(priv, DW_APB_SPI_SSIENR, 1);

	return 0;
}

int dw_apb_spi_ipc_sel(u32 spi_base)
{
	u32 spi_idx;
    u32 val = 0u;
    /* spi-slv0 used for ipc */
    if (spi_base == BASE_DW_APB_SPI_S0) {
        val = readl(SAFETY_GLB_BASE + 0xa4);
        val |= BIT(2);
        writel(SAFETY_GLB_BASE + 0xa4, val);
    } else {
		switch (spi_base) {
		case BASE_DW_APB_SPI_M1:
			spi_idx = 0;
			break;
		case BASE_DW_APB_SPI_M2:
			spi_idx = 1;
			break;
		case BASE_DW_APB_SPI_M3:
			spi_idx = 2;
			break;
		case BASE_DW_APB_SPI_M4:
			spi_idx = 3;
			break;
		case BASE_DW_APB_SPI_M6:
			spi_idx = 4;
			break;
		default:
			printf("dw_apb_spi_ipc_sel failed: invalid spi_base, support safety-domain spi only\n");
			return -1;
			break;
		}

        /* spi-mst used for ipc */
        val = BIT(spi_idx) | spi_idx << 5;
        writel(SAFETY_GLB_BASE + 0xb0, val);
     }
	return 0;
}

int dw_apb_spi_init(u32 spi_base, u32 cs_gpio_group, u32 cs_gpio_offset)
{
	struct dw_apb_spi_priv *priv;
	/* u32 version; */
	u32 gpio_num;

	priv = dw_apb_spi_get_priv(spi_base);
	if (priv == NULL) {
		printf("dw_apb_spi_init get priv failed\n");
		return -1;
	}

	if (0 != dw_apb_spi_clk_enable(spi_base)) {
		printf("dw_apb_spi_init clk enable failed\n");
		return -1;
	}

	priv->regs = spi_base;
	priv->bus_clk_rate = 200000000;	/* default 200M-clk */
	priv->freq = 25000000;			/* max rate 25M */
	dw_write(priv, DW_APB_SPI_SSIENR, 0);
	dw_write(priv, DW_APB_SPI_CTRLR0, 0xffffffff);
	priv->max_xfer = 32;

	if (spi_base == BASE_DW_APB_SPI_S0 || spi_base == BASE_DW_APB_SPI_S1) {
		priv->is_slv = 1;
	} else {
		priv->is_slv = 0;
	}

	/* version = dw_read(priv, DW_APB_SPI_VERSION);
	printf("ssi_version_id=%c.%c%c%c ssi_max_xfer_size=%u\n",
		version >> 24, version >> 16, version >> 8, version, priv->max_xfer); */

	/* Currently only bits_per_word == 8 supported */
	priv->bits_per_word = 8;

	priv->tmode = 0; /* support Tx & Rx at the same time */
	priv->type = 0; /* Motorolla SPI Frame Format */
	priv->loopback = 0; /* loopback for test */

	if (priv->is_slv != 1) {
		/* cs gpio config */
		gpio_num = cs_gpio_group * 32 + cs_gpio_offset;
		if (0 != gpio_set_mode(gpio_num, gpio_mode_output)) {
			printf("dw_apb_spi_init cs gpio is error.\n");
			return -1;
		}
		priv->cs_gpio_num = gpio_num;
		gpio_set_value(gpio_num, 1);
	}

	/* Basic HW init */
	dw_apb_spi_hw_init(priv);

#ifdef CONFIG_SUPPORT_INTERRUPT
	switch (spi_base) {
	case BASE_DW_APB_SPI_M0:
		priv->irq = 79;
		priv->main_domain = 1;
		break;
	case BASE_DW_APB_SPI_M1:
		priv->irq = 15;
		priv->main_domain = 0;
		break;
	case BASE_DW_APB_SPI_M2:
		priv->irq = 16;
		priv->main_domain = 0;
		break;
	case BASE_DW_APB_SPI_M3:
		priv->irq = 17;
		priv->main_domain = 0;
		break;
	case BASE_DW_APB_SPI_M4:
		priv->irq = 18;
		priv->main_domain = 0;
		break;
	case BASE_DW_APB_SPI_M5:
		priv->irq = 79;
		priv->main_domain = 1;
		break;
	case BASE_DW_APB_SPI_M6:
		priv->irq = 19;
		priv->main_domain = 0;
		break;
	case BASE_DW_APB_SPI_M7:
		priv->irq = 79;
		priv->main_domain = 1;
		break;
	case BASE_DW_APB_SPI_S0:
		priv->irq = 20;
		priv->main_domain = 0;
		break;
	case BASE_DW_APB_SPI_S1:
		priv->irq = 79;
		priv->main_domain = 1;
		break;
	default:
		printf("dw_apb_spi_init failed: invalid spi_base\n");
		return -1;
		break;
	}
	/* request irq */
	if (priv->main_domain == 1 && g_main_domain_spi_irq_en == 0) {
		g_main_domain_spi_irq_en = 1;
		request_irq_data(priv->irq, dw_apb_spi_irq_handle, priv);
		enable_irq(priv->irq);
	} else {
		request_irq_data(priv->irq, dw_apb_spi_irq_handle, priv);
		enable_irq(priv->irq);
	}
#endif

	return 0;
}

int dw_apb_spi_deinit(u32 spi_base)
{
#ifdef CONFIG_SUPPORT_INTERRUPT
	struct dw_apb_spi_priv *priv;
	priv = dw_apb_spi_get_priv(spi_base);
	if (priv == NULL) {
		printf("dw_apb_spi_deinit get priv failed\n");
		return -1;
	}
	/* release irq */
	if (priv->main_domain == 1 && g_main_domain_spi_irq_en == 1) {
		g_main_domain_spi_irq_en = 0;
		disable_irq(priv->irq);
		free_irq(priv->irq);
	} else {
		disable_irq(priv->irq);
		free_irq(priv->irq);
	}
#endif
	if (0 != dw_apb_spi_clk_disable(spi_base)) {
		printf("dw_apb_spi_deinit clk disable failed\n");
		return -1;
	}

	return 0;
}

#ifdef DW_APB_SPI_TEST
#ifdef CONFIG_SUPPORT_INTERRUPT
static void dw_apb_spi_test_callback(u8 transfer_okay)
{
	if (1 == transfer_okay) {
		printf("dw_apb_spi_test_callback: transfer okay\n");
	} else {
		printf("dw_apb_spi_test_callback: transfer fail\n");
	}
}
#endif
static struct spi_transfer_info usr_ts;
void dw_apb_spi_test(u32 spi_base)
{
	u8 i;
	u8 send_data[128];
	u8 recv_data[128];

	for (i=0;i<128;i++) {
		send_data[i] = 10+i;
		recv_data[i] = 0;
	}
	usr_ts.tx_buf = send_data;
	usr_ts.rx_buf = recv_data;
	usr_ts.length = 128;
#ifdef CONFIG_SUPPORT_INTERRUPT
	usr_ts.spi_transfer_cb = dw_apb_spi_test_callback;
#endif
	dw_apb_spi_init(spi_base, 1, 0);		/* cs gpio 1_a00 */
	dw_apb_spi_set_mode(spi_base, 0, 8);	/* mode0, 8bit per word */
	dw_apb_spi_set_speed(spi_base, 1000000);/* rate 1M */
	dw_apb_spi_xfer(spi_base, &usr_ts);

	printf("SPI@%lx TEST:\n",spi_base);
	for (i=0;i<128;i++) {
		printf("%d ",recv_data[i]);
		if (i%8 == 7) {
			printf("\n");
		}
	}
	printf("\n");
}
#endif
