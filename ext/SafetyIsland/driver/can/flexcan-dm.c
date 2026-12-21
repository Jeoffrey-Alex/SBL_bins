#include "can.h"
#include "printf.h"
#include "flexcan.h"

#ifndef PRODUCT_SBL_DL
#include "flexcan_enhancefifo_irq.h"
#endif


#ifdef BOARD_HAPS
#define FLEXCAN_SYS_CLK			5000000
#elif defined(PRODUCT_SBL_DL)
#define FLEXCAN_SYS_CLK			20000000
#else
#define FLEXCAN_SYS_CLK			80000000
#endif

/* Each extended ID is stored in two regs
 * Extended ID filter's number is NEXIF.
 * Number of extended table is 4,reg-ERFFEL0~7 */
#define FLEXCAN_ERFCR_NEXIF			0x04
/* Each standard ID is stored in one reg
 * Standard ID filter's number is 2 * (NFE - NEXIF +1)
 * Number of standard table is 12,reg-ERFFEL8~19 */
#define FLEXCAN_ERFCR_NFE			0x09
#define FLEXCAN_TXMB_IDX			4U

static uint32_t g_flexcan_frame_brs = 0; /* if bit rate switch */
uint32_t g_flexcan_frame_len[16] = {0,1,2,3,4,5,6,7,8,12,16,20,24,32,48,64};

#ifndef PRODUCT_SBL_DL
static void flexcan_clk_enable(CAN_Type* CanBase)
{
	uint8_t u8CtrlId;
	u32 temp = 0, addr = 0;
    u8CtrlId = Get_CanId_By_CANBase(CanBase);
	if(u8CtrlId == 0xFF)
	{
		return;
	}
	if(u8CtrlId > 1)
	{
		/* 1. main domain clk_main_can_pe_sel enable*/
		addr = SAFETY_WRAP_CLK_MUX_0;
		temp = readl(addr);
		temp |= (0x2 << 14); //clk_main_can_pe_sel 80M
		writel(temp, addr);

		/*  safety Global clock enable clk_m_eb_0*/
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_M_EB0;
		temp = readl(addr);
		temp |= BIT(8); //clk_safe_can_pe_eb
		writel(temp, addr);
	}
	else
	{
		//1. main domain clk_main_can_pe_sel enable
		addr = PERIPH_SYS_CLK_RST_BASE + PERIPH_SYS_CLK_RST_CLK_MUX0;
		temp = readl(addr);
		temp |= (0x2 << 10); //clk_main_can_pe_sel
		writel(temp, addr);

		//2. enable clk_main_can_pe
		addr = PERIPH_SYS_CLK_RST_BASE + PERIPH_SYS_CLK_RST_CLK_M_EB_0; // clk_m_eb_0
		temp = readl(addr);
		temp |= BIT(6); //clk_main_can_pe_eb
		writel(temp, addr);
	}

	switch (u8CtrlId)
    {
        case 0:
		addr = PERIPH_SYS_CK_RST_BASE + PERIPH_SYS_CLK_RST_SW_RST_1; // sw_rst_1
		temp = readl(addr);
		temp &= (~BIT(15)); //can0_sw_prst
		temp &= (~BIT(17)); //can0_core_sw_rst
		writel(temp, addr);
		temp = 0;
		addr = PERIPH_SYS_CK_RST_BASE + PERIPH_SYS_CLK_RST_CLK_G_EB1; // clk_g_eb_1
		temp = readl(addr);
		temp |= BIT(5); //pclk_can0_eb
		temp |= BIT(7); //clk_can0_core_eb
		writel(temp, addr);
            break;

        case 1:
		addr = PERIPH_SYS_CK_RST_BASE + PERIPH_SYS_CLK_RST_SW_RST_1; // sw_rst_1
		temp = readl(addr);
		temp &= (~BIT(16)); //can1_sw_prst
		temp &= (~BIT(18)); //can1_core_sw_rst
		writel(temp, addr);
		temp = 0;
		addr = PERIPH_SYS_CK_RST_BASE + PERIPH_SYS_CLK_RST_CLK_G_EB1; // clk_g_eb_1
		temp = readl(addr);
		temp |= BIT(6); //pclk_can1_eb
		temp |= BIT(8); //clk_can1_core_eb
		writel(temp, addr);

            break;
        case 2:
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST1; // sw_rst_1
		temp = readl(addr);
		temp &= (~BIT(30)); //can2_sw_prst
		writel(temp, addr);
		temp = 0;
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST2; // sw_rst_2
		temp = readl(addr);
		temp &= (~BIT(3)); //can2_core_sw_rst
		temp &= (~BIT(8)); //can2_tmr_sw_rst
		writel(temp, addr);
		temp = 0;
		addr = CLK_RST_DEV_BASE + CAN_SOFT_RESET; // soft reset
		temp = readl(addr);
		temp &= (~BIT(0)); //can2_sw_reset
		writel(temp, addr);
		temp = 0;
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB1; // clk_g_eb_1
		temp = readl(addr);
		temp |= BIT(20); //pclk_safe_can2_eb
		temp |= BIT(25); //clk_safe_can2_core_eb
		temp |= BIT(30); //time_stamp_clk_safe_can2_eb
		writel(temp, addr);

            break;
        case 3:
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST1; // sw_rst_1
		temp = readl(addr);
		temp &= (~BIT(31)); //can3_sw_prst
		writel(temp, addr);
		temp = 0;
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST2; // sw_rst_2
		temp = readl(addr);
		temp &= (~BIT(4)); //can3_core_sw_rst
		temp &= (~BIT(9)); //can3_tmr_sw_rst
		writel(temp, addr);
		temp = 0;
		addr = CLK_RST_DEV_BASE + CAN_SOFT_RESET; // soft reset
		temp = readl(addr);
		temp &= (~BIT(1)); //can3_sw_reset
		writel(temp, addr);
		temp = 0;
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB1; // clk_g_eb_1
		temp = readl(addr);
		temp |= BIT(21); //pclk_safe_can3_eb
		temp |= BIT(26); //clk_safe_can3_core_eb
		temp |= BIT(31); //time_stamp_clk_safe_can3_eb
		writel(temp, addr);

            break;
        case 4:
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST2; // sw_rst_2
		temp = readl(addr);
		temp &= (~BIT(0)); //can4_sw_prst
		temp &= (~BIT(5)); //can4_core_sw_rst
		temp &= (~BIT(10)); //can4_tmr_sw_rst
		writel(temp, addr);
		temp = 0;
		addr = CLK_RST_DEV_BASE + CAN_SOFT_RESET; // soft reset
		temp = readl(addr);
		temp &= (~BIT(2)); //can4_sw_reset
		writel(temp, addr);
		temp = 0;
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB1; // clk_g_eb_1
		temp = readl(addr);
		temp |= BIT(22); //pclk_safe_can4_eb
		temp |= BIT(27); //clk_safe_can4_core_eb
		writel(temp, addr);
		temp = 0;
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB2; // clk_g_eb_2
		temp = readl(addr);
		temp |= BIT(0); //time_stamp_clk_safe_can4_eb
		writel(temp, addr);
            break;
        case 5:
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST2; // sw_rst_2
		temp = readl(addr);
		temp &= (~BIT(1)); //can5_sw_prst
		temp &= (~BIT(6)); //can5_core_sw_rst
		temp &= (~BIT(11)); //can5_tmr_sw_rst
		writel(temp, addr);

		addr = CLK_RST_DEV_BASE + CAN_SOFT_RESET; // soft reset
		temp = readl(addr);
		temp &= (~BIT(3)); //can5_sw_reset
		writel(temp, addr);

		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB1; // clk_g_eb_1
		temp = readl(addr);
		temp |= BIT(23); //pclk_safe_can5_eb
		temp |= BIT(28); //clk_safe_can5_core_eb
		writel(temp, addr);
		temp = 0;
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB2; // clk_g_eb_2
		temp = readl(addr);
		temp |= BIT(1); //time_stamp_clk_safe_can5_eb
		writel(temp, addr);
            break;
        case 6:
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST2; // sw_rst_2
		temp = readl(addr);
		temp &= (~BIT(2)); //can6_sw_prst
		temp &= (~BIT(7)); //can6_core_sw_rst
		temp &= (~BIT(12)); //can6_tmr_sw_rst
		writel(temp, addr);
		temp = 0;
		addr = CLK_RST_DEV_BASE + CAN_SOFT_RESET; // soft reset
		temp = readl(addr);
		temp &= (~BIT(4)); //can6_sw_reset
		writel(temp, addr);
		temp = 0;
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB1; // clk_g_eb_1
		temp = readl(addr);
		temp |= BIT(24); //pclk_safe_can6_eb
		temp |= BIT(29); //clk_safe_can6_core_eb
		writel(temp, addr);
		temp = 0;
		addr = CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB2; // clk_g_eb_2
		temp = readl(addr);
		temp |= BIT(2); //time_stamp_clk_safe_can6_eb
		writel(temp, addr);
            break;
        default:
            break;
    }

}
#endif

static int flexcan_dm_setrate(struct dm_can_device *plat, struct can_rate_info configs)
{
	if (configs.bit_ratefd < configs.bit_rate) {
		configs.bit_ratefd = configs.bit_rate;
	}
	if (configs.bit_ratefd == configs.bit_rate) {
		g_flexcan_frame_brs = 0;
	} else {
		g_flexcan_frame_brs = 1;
	}

	if (kStatus_Success != FLEXCAN_SetFDBitRate((CAN_Type *)plat->base, plat->clock_hz, configs.bit_rate, configs.bit_ratefd)) {
		printf("flexcan setconfig: setFDBitRAte failed!\n");
		return -1;
	}

	return 0;
}

static int flexcan_dm_setfilter(struct dm_can_device *plat, struct can_filter_info configs)
{
	flexcan_enhanced_rx_fifo_config_t fifo_config;
	uint32_t filter[32];
	uint32_t idx = 0;
	uint32_t i;

	if (configs.filter_extended_num > FLEXCAN_ERFCR_NEXIF ||
			configs.filter_standard_num > 2 * (FLEXCAN_ERFCR_NFE - FLEXCAN_ERFCR_NEXIF + 1))
	{
		printf("flexcan set filter:number of filter ID is greater than MAX!\n");
		return -1;
	}
	if (configs.filter_extended_num == 0 && configs.filter_standard_num == 0) {
		printf("flexcan set filter:none parameter available!\n");
		return 0;
	}
	/* number of extended filter(ext_num) is extendIdFilterNum,
	 * reg:ERFFEL[0 : 2*ext_num -1] save extended filter table
	 * number of standard filter(std_num) is 2*(idFilterPairNum - extendIdFilterNum +1)
	 * reg:ERFFEL[2*ext_num : 2*ext_num + std_num -1] save standard filter table*/
	if (configs.filter_extended_num > 0) {
		if (configs.filter_ex == NULL) {
			printf("flexcan set filter:extended filter table is NULL!\n");
			return -1;
		}
		idx = 0;
		for (i = 0; i < configs.filter_extended_num; i++) {
			filter[idx] = 0;
			filter[idx+1] = 0;

			if (configs.filter_ex[i].type == E_CAN_FRAME_TYPE_REMOTE) {
				filter[idx] |= BIT(29);
				filter[idx+1] |= BIT(29);
			}

			switch (configs.filter_ex[i].format) {
			case E_CAN_FT_FORMAT_ONE:
				filter[idx] |= configs.filter_ex[i].id1;		/* mask */
				filter[idx+1] |= configs.filter_ex[i].id0;		/* ID */
				break;
			case E_CAN_FT_FORMAT_TWO:
				filter[idx] |= BIT(31);
				filter[idx+1] |= BIT(31);
				filter[idx] |= configs.filter_ex[i].id0;		/* id0 */
				filter[idx+1] |= configs.filter_ex[i].id1;		/* id1 */
				break;
			case E_CAN_FT_FORMAT_RANGE:
				filter[idx] |= BIT(30);
				filter[idx+1] |= BIT(30);
				filter[idx] |= configs.filter_ex[i].id0;		/* min */
				filter[idx+1] |= configs.filter_ex[i].id1;		/* max */
				break;
			default:
				break;
			}

			idx += 2;
		}
	}
	if (configs.filter_standard_num > 0) {
		if (configs.filter_st == NULL) {
			printf("flexcan set filter:standard filter table is NULL!\n");
			return -1;
		}
		idx = FLEXCAN_ERFCR_NEXIF * 2;

		for (i = 0; i < configs.filter_standard_num; i++) {
			filter[idx] = 0;

			if (configs.filter_st[i].type == E_CAN_FRAME_TYPE_REMOTE) {
				filter[idx] |= BIT(11) | BIT(27);
			}

			switch (configs.filter_st[i].format) {
			case E_CAN_FT_FORMAT_ONE:
				filter[idx] |= configs.filter_st[i].id1;				/* mask */
				filter[idx] |= (configs.filter_st[i].id0 << 16);		/* ID */
				break;
			case E_CAN_FT_FORMAT_TWO:
				filter[idx] |= BIT(31);
				filter[idx] |= configs.filter_st[i].id0;				/* id0 */
				filter[idx] |= (configs.filter_st[i].id1 << 16);		/* id1 */
				break;
			case E_CAN_FT_FORMAT_RANGE:
				filter[idx] |= BIT(30);
				filter[idx] |= configs.filter_st[i].id0;				/* min */
				filter[idx] |= (configs.filter_st[i].id1 << 16);		/* max */
				break;
			default:
				break;
			}

			idx += 1;
		}

	}

	fifo_config.idFilterTable = filter;
	fifo_config.idFilterPairNum = configs.filter_standard_num;
	fifo_config.extendIdFilterNum = configs.filter_extended_num * 2;

	FLEXCAN_SetEnhancedFilterConfig((CAN_Type *)plat->base, &fifo_config, true);

	return 0;
}

static ssize_t flexcan_dm_recv(struct dm_can_device *plat, struct can_frame_info *buf, uint32_t len)
{
	uint32_t i;
	uint32_t ret = 0;
	flexcan_fd_frame_t rx_mb;

	/*while(kStatus_Success != FLEXCAN_TransferReceiveEnhancedFifoBlocking((CAN_Type *)plat->base, &rx_mb)) {
	}*/
	ret = FLEXCAN_TransferReceiveEnhancedFifoBlocking((CAN_Type *)plat->base, &rx_mb);

	if (kStatus_Success != ret) {
		return 0;
	}

	if (rx_mb.id != 0) {
		/* bit32 switch to bit8 */
		for (i = 0; i < (g_flexcan_frame_len[rx_mb.length]); i++) {
			if(i == len) {
				/* break when length match with user buf length */
				break;
			}
			buf->buf[i] = (uint8_t)(rx_mb.dataWord[i/4U] >> (8 * (3 - (i % 4U))));
		}
		buf->mode = rx_mb.edl;
		buf->type = rx_mb.type;
		buf->format = rx_mb.format;
		if (buf->format == E_CAN_FRAME_FORMAT_STANDARD) {
			buf->id = rx_mb.id >> CAN_ID_STD_SHIFT;
		} else {
			buf->id = rx_mb.id;
		}
		buf->len = g_flexcan_frame_len[rx_mb.length];

		if (buf->type == E_CAN_FRAME_TYPE_REMOTE) {
			ret = 0xff;
		} else {
			/* not support, if data length is zero CAN data frame */
			/* ret = g_flexcan_frame_len[rx_mb.length]; */
			ret = len;
		}
	}

	return ret;
}

static int flexcan_dm_xfer(struct dm_can_device *plat, const struct can_frame_info *frame)
{
	uint32_t i;
	flexcan_fd_frame_t mb;
	mb.id = frame->id;
	mb.edl = frame->mode;
	mb.type = frame->type;
	mb.format = frame->format;
	mb.brs = g_flexcan_frame_brs;
	mb.length = frame->len;

	if (frame->len >= E_CAN_FRAME_LENGTH_8) {
		for (i = 0; i < (g_flexcan_frame_len[frame->len] / 4); i++) {
			mb.dataWord[i] = frame->buf[i*4]<<24 | frame->buf[i*4+1]<<16 | frame->buf[i*4+2]<<8 | frame->buf[i*4+3];
		}
	} else {
		(void)ax_memcpy(&mb.dataByte3, frame->buf, frame->len);
	}

	if (kStatus_Success != FLEXCAN_TransferFDSendBlocking((CAN_Type *)plat->base, FLEXCAN_TXMB_IDX, &mb)) {
		printf("flexcan send failed!\n");
		return -1;
	}
	return 0;
}

#if 0
static int flexcan_dm_xfer_test(struct dm_can_device *plat)
{
	uint8_t i;
	uint8_t buf[64];
	struct can_frame_info frame;
	struct can_rate_info rate;

	rate.bit_rate = 500000;
	rate.bit_ratefd = 1000000;
	if(0 != flexcan_dm_setrate(plat, rate)) {
		printf("flexcan test set rate failed!\n");
		return -1;
	}

	for (i = 0; i < 64; i++) {
		buf[i] = i;
	}
	//frame.mode = E_CAN_MODE_CAN;
	frame.mode = E_CAN_MODE_CANFD;
	frame.type = E_CAN_FRAME_TYPE_DATA;
	frame.format = E_CAN_FRAME_FORMAT_STANDARD;
	frame.id = 0x57b;
	frame.len = E_CAN_FRAME_LENGTH_64;
	//frame.len = E_CAN_FRAME_LENGTH_8;
	frame.buf = buf;

	flexcan_dm_xfer(plat, &frame);	/* send test*/

	printf("flexcan recv test start!\n");
RECV_TEST:
	if (flexcan_dm_recv(plat, &frame) > 0) {
		printf("glexcan recv ID%x\n",frame.id);
		for (i = 0; i < frame.len; i++) {
			printf("%x ",frame.buf[i]);
			if (i%8 == 7) {
				printf("\n");
			}
		}
		printf("\n");
	}
	goto RECV_TEST;

	return 0;
}
#endif

static int flexcan_dm_init(struct dm_can_device *plat)
{
	/* uint32_t filter_id[2] = {0}; */
	flexcan_config_t config_info;
	flexcan_enhanced_rx_fifo_config_t fifo_config;
	struct can_rate_info rate;

	/* number of extended filter(ext_num) is extendIdFilterNum,
	 * reg:ERFFEL[0 : 2*ext_num -1] save extended filter table
	 * number of standard filter(std_num) is 2*(idFilterPairNum - extendIdFilterNum +1)
	 * reg:ERFFEL[2*ext_num : 2*ext_num + std_num -1] save standard filter table.
	 * idFilterTable[0:ext_num-1]:extended filter id
	 * idFilterTable[ext_num:ext_num + std_num - 1]:standard filter id */
	fifo_config.idFilterTable = NULL;
	fifo_config.idFilterPairNum = FLEXCAN_ERFCR_NFE;
	fifo_config.extendIdFilterNum = FLEXCAN_ERFCR_NEXIF;
	fifo_config.fifoWatermark = 3;
	fifo_config.dmaPerReadLength = kFLEXCAN_19WordPerRead;
	fifo_config.priority = kFLEXCAN_RxFifoPrioHigh;

	rate.bit_rate = 500000;
	rate.bit_ratefd = 1000000;
	g_flexcan_frame_brs = 1;

	FLEXCAN_GetDefaultConfig(&config_info);
 	/* config_info.enableLoopBack       = true; */
	FLEXCAN_FDInit((CAN_Type *)plat->base, &config_info, plat->clock_hz, kFLEXCAN_64BperMB);
	FLEXCAN_SetFDTxMbConfig((CAN_Type *)plat->base, FLEXCAN_TXMB_IDX, true);
	FLEXCAN_SetEnhancedRxFifoConfig((CAN_Type *)plat->base, &fifo_config, true);

	if(0 != flexcan_dm_setrate(plat, rate)) {
		printf("flexcan test set rate failed!\n");
		return -1;
	}

	/* flexcan_dm_xfer_test(plat); */
	printf("\nflexcan init okay\n");
	return 0;
}

struct dm_can_ops flexcan_ops = {
	#ifndef PRODUCT_SBL_DL
	.can_recv_isr_cb = NULL_PTR,
	#endif
	.can_recv = flexcan_dm_recv,
	.can_xfer = flexcan_dm_xfer,
	.can_setrate = flexcan_dm_setrate,
	.can_setfilter = flexcan_dm_setfilter,
	.can_init = flexcan_dm_init,
};

#ifndef PRODUCT_SBL_DL
void dm_can_deviceregister_canbase(struct udevice *udev,unsigned long Can_Base)
{
	udev->ops = &flexcan_ops;
	udev->plat->base = Can_Base;
	udev->plat->clock_hz = FLEXCAN_SYS_CLK;
	flexcan_clk_enable((CAN_Type *)Can_Base);
}
#else
void dm_can_deviceregister(struct udevice *udev)
{
	udev->ops = &flexcan_ops;
	udev->plat->base = CAN0_BASE;
	udev->plat->clock_hz = FLEXCAN_SYS_CLK;
}
#endif