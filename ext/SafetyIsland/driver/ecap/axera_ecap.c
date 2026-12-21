/*
 * (C) Copyright AXERA
 * Author: AXERA
 *
 * Support for the AXERA ECAP module.
 */

#include "irqchip.h"
#include "printf.h"
#include "timer.h"
#include "axera_ecap.h"
#include "axera_ecap_reg.h"

#define CONFIG_ECAP_AXERA_FPGA_TEST	1
#ifdef CONFIG_ECAP_AXERA_FPGA_TEST
//#define COUNT_PER_USEC				10	/* core clk is 10M on haps */
#define COUNT_PER_USEC				8	/* core clk is 10M on haps */
#else
#define COUNT_PER_USEC				8	/* core clk is 8M */
#endif

static struct ax_ecap_pwm_info *g_pwm_info = NULL;	/* used for long CMD,which greater than 8 bits */
static struct ax_ecap_recv_info *g_recv_info = NULL;
static u32 g_ecap_buf[AXERA_ECAP_CH_CNT][96] = {0};	/* save data and status */
static u32 g_buf_idx[AXERA_ECAP_CH_CNT] = {0};		/* save ecap buf index */
static u8 g_cap_idx[AXERA_ECAP_CH_CNT] = {0};		/* save ecap capture index */
static u32 g_timeout_data_us = 30000;				/* save timeout time of data */
static u32 g_timeout_status_us = 0;					/* save timeout time of status */
static u32 g_pwm_chs = 0;							/* channels used for output */
static u32 g_timeout_idx = 0;						/* which timeout timer used */
static u32 g_ecap_status = 0;						/* ecap run status */
static u32 g_ecap_irq_mask = 0;						/* ecap irq mask config */

#ifdef CONFIG_ECAP_AXERA_FPGA_TEST
static u32 g_timeout_test = 0;
static u32 g_irq_timeout_cnt = 0;
static u32 g_irq_tx_cnt = 0;
static u32 g_irq_rx_cnt = 0;
static int g_irq_handle_cnt = -4;
static u32 g_irq_handle_time[64] = {0};
static u32 g_ecap_idx_debug[64] = {0};
#endif

static inline u32 axera_ecap_get_chx(u32 chx_check, u32 *chx);

#ifdef CONFIG_ECAP_AXERA_FPGA_TEST
void axera_ecap_dump_reg(void)
{
	u32 i,reg;
	for(i=0; i<430; i++) {
		reg = readl(i*0x4 + ECAP_BASE_ADDR);
		printf("reg0x%x = 0x%x \n", i*0x4, reg);
	}
}
void axera_ecap_test_reg(void)
{
	writel(0x500, 0x70 + ECAP_BASE_ADDR);
	printf("%s  reg0x70 = 0x%x\n",__func__,readl(0x70 + ECAP_BASE_ADDR));

}
#endif

static void axera_ecap_clear_irq(void)
{
	writel(0x0fff0fff, ECAP_REG_ECAP_INT_MASK + ECAP_BASE_ADDR);	/* mask all capture and pwm irq */
	writel(0x0fff0fff, ECAP_REG_ECAP_INT_CLR + ECAP_BASE_ADDR);		/* clear all capture and pwm irq */
	writel(0x03, ECAP_REG_ECAP_CAP_TIMEOUT_MASK + ECAP_BASE_ADDR);	/* mask all timeout irq */
	writel(0x03, ECAP_REG_ECAP_CAP_TIMEOUT_CLR + ECAP_BASE_ADDR);	/* clear all timeout irq */
}

static int axera_ecap_setup_pwm(struct ax_ecap_pwm_info *pwm_info)
{
	u32 ch_nums;
	u32 pwm_nums;
	u32 pwm_idx;
	u32 reg;
	u32 pulse_h, pulse_l;
	u32 channels[AXERA_ECAP_CH_CNT];

	if (pwm_info->pulse_us[0] == 0) {
		printf("setup_pwm:parameter is error!\n");
		return -EINVAL;
	}
	if (pwm_info->pwm_cycle_num > ECAP_PWM_CFG_MAX_CNT) {
		pwm_nums = ECAP_PWM_CFG_MAX_CNT;
	} else {
		pwm_nums = pwm_info->pwm_cycle_num;
	}
	/* config pwm for tx channels */
	ch_nums = axera_ecap_get_chx(pwm_info->tx_channels, channels); /* check which channels used */
	if (ch_nums > 0) {
		while (ch_nums > 0) {
			ch_nums--;

			//printf("set_pwm:ch[%d] pmt0[%d]\n",channels[ch_nums], pwm_info->pulse_us[0]);
			for (pwm_idx = 0; pwm_idx < pwm_nums; pwm_idx++) {
				if (pwm_info->pulse_us[pwm_idx] == 0) {
					break;
				}
			//printf("setup_pwm:ch[%d] parameter[%d]\n",channels[ch_nums], pwm_info->pulse_us[pwm_idx]);
				/* check polarity default */
				if (0 != (g_ecap_status & E_ECAP_STATUS_POLARITY_HIGH)) {
					/* calculate counter value */
					pulse_l = (u32)(pwm_info->pulse_us[pwm_idx] * COUNT_PER_USEC);
					pulse_h = (u32)((pwm_info->period_us[pwm_idx] - pwm_info->pulse_us[pwm_idx]) * COUNT_PER_USEC);

					/* check value valid */
					if (pulse_l > ECAP_PULSE_L_MAX_VAL) {
						pulse_l = ECAP_PULSE_L_MAX_VAL;
					}
					if (pulse_h > ECAP_PULSE_H_MAX_VAL) {
						pulse_h = ECAP_PULSE_H_MAX_VAL;
					}

					writel(pulse_l - 1, ECAP_REG_ECAPN_PWMX_HCNT(channels[ch_nums], pwm_idx) + ECAP_BASE_ADDR);
					writel(pulse_h - 1, ECAP_REG_ECAPN_PWMX_LCNT(channels[ch_nums], pwm_idx) + ECAP_BASE_ADDR);
				} else {
					/* calculate counter value */
					pulse_h = (u32)(pwm_info->pulse_us[pwm_idx] * COUNT_PER_USEC);
					pulse_l = (u32)((pwm_info->period_us[pwm_idx] - pwm_info->pulse_us[pwm_idx]) * COUNT_PER_USEC);

					/* check value valid */
					if (pulse_l > ECAP_PULSE_L_MAX_VAL) {
						pulse_l = ECAP_PULSE_L_MAX_VAL;
					}
					if (pulse_h > ECAP_PULSE_H_MAX_VAL) {
						pulse_h = ECAP_PULSE_H_MAX_VAL;
					}

					writel(pulse_l - 1, ECAP_REG_ECAPN_PWMX_LCNT(channels[ch_nums], pwm_idx) + ECAP_BASE_ADDR);
					writel(pulse_h - 1, ECAP_REG_ECAPN_PWMX_HCNT(channels[ch_nums], pwm_idx) + ECAP_BASE_ADDR);
				}
			}
			if (pwm_idx == 0U) {
				printf("setup_pwm:parameter is none!\n");
				return -EINVAL;
			}

			reg = readl(ECAP_REG_ECAPN_PWM_CFG(channels[ch_nums]) + ECAP_BASE_ADDR);
			/* config valid pwm group */
			reg &= (~BITF_ECAPN_PWM_CFG_VALID_MASK);	/* bit valid mask clear 0 */
			reg |= ((pwm_idx - 1) << BITF_ECAPN_PWM_CFG_VALID_IDX);

			if (pwm_info->pwm_cycle_num > ECAP_PWM_CFG_MAX_CNT) {
				reg |= BITF_ECAPN_PWM_CFG_MODE_CONT;	/* continuous output pwm */
			} else {
				reg &= BITF_ECAPN_PWM_CFG_MODE_SING;	/* single output pwm */
			}
			writel(reg, ECAP_REG_ECAPN_PWM_CFG(channels[ch_nums]) + ECAP_BASE_ADDR);
		}

		g_pwm_chs |= pwm_info->tx_channels;	/* output channel */
		if (pwm_info->pwm_cycle_num > ECAP_PWM_CFG_MAX_CNT) {
			//printf("111continues mode num[%d]\n",pwm_info->pwm_cycle_num);
			g_ecap_status &= (~E_ECAP_STATUS_PWM_SIGNAL);
			g_ecap_status |= E_ECAP_STATUS_PWM_CONTINUES;
			pwm_info->pwm_cycle_num -= ECAP_PWM_CFG_MAX_CNT;
			pwm_info->pulse_us += ECAP_PWM_CFG_MAX_CNT;
			pwm_info->period_us += ECAP_PWM_CFG_MAX_CNT;
		} else {
			//printf("222signal mode num[%d]\n",pwm_info->pwm_cycle_num);
			g_ecap_status &= (~E_ECAP_STATUS_PWM_CONTINUES);
			g_ecap_status |= E_ECAP_STATUS_PWM_SIGNAL;
		}

		return 0;
	}
	printf("setup_pwm:channels is none!\n");
	return -1;
}

static int axera_ecap_setup_pad_mode(enum ax_ecap_pad_mode pad_mode)
{
	u32 reg;
	u32 i;

	/* config pad mode for all CH */
	for (i = 0; i < AXERA_ECAP_CH_CNT; i++) {
		reg = readl(ECAP_REG_ECAPN_MODE(i) + ECAP_BASE_ADDR);
		if (E_ECAP_PAD_MODE_DOUBLE == pad_mode) {
			reg &= BITF_ECAPN_MODE_DOUBLE;
			g_ecap_status &= (~E_ECAP_STATUS_PAD_SIGNAL);
			g_ecap_status |= E_ECAP_STATUS_PAD_DOUBLE;
		} else {
			reg |= BITF_ECAPN_MODE_SINGLE;
			g_ecap_status &= (~E_ECAP_STATUS_PAD_DOUBLE);
			g_ecap_status |= E_ECAP_STATUS_PAD_SIGNAL;
		}

		writel(reg, ECAP_REG_ECAPN_MODE(i) + ECAP_BASE_ADDR);
	}

	return 0;
}

static int axera_ecap_setup_polarity(enum ax_ecap_pwm_polarity pwm_polarity)
{
	u32 i;
	u32 reg;

	/* config polarity mode for all CH */
	for (i = 0; i < AXERA_ECAP_CH_CNT; i++) {
		reg = readl(ECAP_REG_ECAPN_PWM_CFG(i) + ECAP_BASE_ADDR);
		if (E_ECAP_PWM_POLARITY_LOW == pwm_polarity) {
			reg &= BITF_ECAPN_PWM_CFG_POLAR_L;
			g_ecap_status &= (~E_ECAP_STATUS_POLARITY_HIGH);
			g_ecap_status |= E_ECAP_STATUS_POLARITY_LOW;
		} else {
			reg |= BITF_ECAPN_PWM_CFG_POLAR_H;
			g_ecap_status &= (~E_ECAP_STATUS_POLARITY_LOW);
			g_ecap_status |= E_ECAP_STATUS_POLARITY_HIGH;
		}
		writel(reg, ECAP_REG_ECAPN_PWM_CFG(i) + ECAP_BASE_ADDR);
	}
	/* enable OE, make the configuration effective */
	writel(0xfff, ECAP_REG_PWM_OE_CTL + ECAP_BASE_ADDR);

	return 0;
}

static int axera_ecap_setup_cap_mode(enum ax_ecap_cap_mode cap_mode)
{
	u32 i;
	u32 reg;
	/* config capture mode for all CH */
	for (i = 0; i < AXERA_ECAP_CH_CNT; i++) {
		reg = readl(ECAP_REG_ECAPN_CAP_CFG(i) + ECAP_BASE_ADDR);
		reg &= (~BITF_ECAPN_CAP_CFG_EDGE_MASK);	/* bit capture mode mask clear 0 */

		switch (cap_mode) {
		case E_ECAP_CAP_MODE_SIGNAL_RISING:
			reg |= BITF_ECAPN_CAP_CFG_POSEDGE;
			break;
		case E_ECAP_CAP_MODE_SIGNAL_FALLING:
			reg |= BITF_ECAPN_CAP_CFG_NEGEDGE;
			break;
		case E_ECAP_CAP_MODE_DOUBLE_EDGE:
			reg |= BITF_ECAPN_CAP_CFG_DUALEDGE;
			break;
		case E_ECAP_CAP_MODE_PULSE_LOW:
			reg |= BITF_ECAPN_CAP_CFG_LOWLEVEL;
			break;
		case E_ECAP_CAP_MODE_PULSE_HIGH:
			reg |= BITF_ECAPN_CAP_CFG_HIGHLEVEL;
			break;
		default:
			printf("setup_cap_mode:parameter is error!\n");
			return -EINVAL;
			break;
		}
		writel(reg, ECAP_REG_ECAPN_CAP_CFG(i) + ECAP_BASE_ADDR);
	}

	return 0;
}

/* when do you update the shadow for capture, timeout0 irq or timeout1 irq.
 * when timeout irq, HW update capture REG auto. */
static int axera_ecap_setup_cap_update_sel(enum ax_ecap_ch chx, u32 timeout_idx)
{
	u32 reg;

	reg = readl(ECAP_REG_ECAPN_CAP_CFG(chx) + ECAP_BASE_ADDR);
	if (0 == timeout_idx) {
		reg &= BITF_ECAPN_CAP_CFG_UPDATE_SEL0;		/* sel timeout0 */
	} else {
		reg |= BITF_ECAPN_CAP_CFG_UPDATE_SEL1;		/* sel timeout1 */
	}
	writel(reg, ECAP_REG_ECAPN_CAP_CFG(chx) + ECAP_BASE_ADDR);

	return 0;
}

/* when do you switch on capture mode, SW control enable or HW pwm end enable.
 * when select HW mode, select a pwm channel bind with capture channel,
 * when pwm channel pwn output done, HW switch on capture channel capture mode auto.
 * when select SW mode, SW switch on capture channel capture mode when pwm end IRQ. */
static int axera_ecap_setup_cap_switch_sel(enum ax_ecap_cap_switch_mode mode)
{
	u32 i,reg;
	/* config pad mode for all CH */
	for (i = 0; i < AXERA_ECAP_CH_CNT; i++) {
		reg = readl(ECAP_REG_ECAPN_CAP_CFG(i) + ECAP_BASE_ADDR);

		reg &= (~BITF_ECAPN_CAP_CFG_SYNC_MASK);				/* ecapn_cap_pwm_end_sel clear 0 */
		reg |= (i << BITF_ECAPN_CAP_CFG_SYNC_OFFSET);		/* config bind self */

		if (E_ECAP_CAP_SWITCH_MODE_SW == mode) {			/* capture mode switch by SW */
			reg &= BITF_ECAPN_CAP_CFG_CAP_MODE_SW;
			g_ecap_status &= (~E_ECAP_STATUS_CAP_SWITCH_HW);
			g_ecap_status |= E_ECAP_STATUS_CAP_SWITCH_SW;
		} else {
			reg |= BITF_ECAPN_CAP_CFG_CAP_MODE_HW;
			g_ecap_status &= (~E_ECAP_STATUS_CAP_SWITCH_SW);
			g_ecap_status |= E_ECAP_STATUS_CAP_SWITCH_HW;
		}
		writel(reg, ECAP_REG_ECAPN_CAP_CFG(i) + ECAP_BASE_ADDR);
	}

	return 0;
}

static int axera_ecap_setup_timerout(u32 timeout_idx, u32 timeout_us)
{
	/* config timeout */
	if (timeout_us > 0) {
		timeout_us = (u32)(timeout_us * COUNT_PER_USEC);
		if (timeout_us > ECAP_TIMEOUT_MAX_VAL) {
			printf("ecap setup timeout:value is error!\n");
			return -1;
		}

		if (0 == timeout_idx) {	/* setup timeout all channels */
			writel(BITF_ECAP_REG_ECAP_TIMEOUT_DEF, ECAP_REG_ECAP_CAP_TIMEOUT1 + ECAP_BASE_ADDR);
			writel(timeout_us, ECAP_REG_ECAP_CAP_TIMEOUT0 + ECAP_BASE_ADDR);
		} else {
			writel(BITF_ECAP_REG_ECAP_TIMEOUT_DEF, ECAP_REG_ECAP_CAP_TIMEOUT0 + ECAP_BASE_ADDR);
			writel(timeout_us, ECAP_REG_ECAP_CAP_TIMEOUT1 + ECAP_BASE_ADDR);
		}

		return 0;
	}

	return -1;
}

static int axera_ecap_setup_irqnum_mask(enum ax_ecap_ch chx, u32 type, u32 mask)
{
	u32 reg;

	if (mask > ECAP_IRQ_MASK_MAX_CNT) {
		printf("setup_irqmask:parameter is error!\n");
		return -EINVAL;
	}
	if (E_ECAP_IRQ_MASK_CAP == type) { /* capture irq num mask */
		/* config rx mask */
		reg = readl(ECAP_REG_ECAPN_CAP_CFG(chx) + ECAP_BASE_ADDR);
		reg &= (~BITF_ECAPN_CAP_CFG_RX_MASK);	/* bit rx mask clear 0 */
		if (mask > 0) {
			reg |= (mask << BITF_ECAPN_CAP_CFG_RX_MASK_IDX);
		}
		writel(reg, ECAP_REG_ECAPN_CAP_CFG(chx) + ECAP_BASE_ADDR);
	} else {
		printf("setup_irqmask:type is error!\n");
		return -EINVAL;
	}
	//printf("ecap %sirq num mask [%d]\n", type==E_ECAP_IRQ_MASK_CAP ? "rx" : "tx", mask);

	return 0;
}

static int axera_ecap_setup_shadow(u32 idx)
{
	if (0 == idx) {
		/* update timeout */
		if (g_timeout_status_us > 0) {
			axera_ecap_setup_timerout(g_timeout_idx, g_timeout_status_us);
		}

		if (0 != (g_ecap_status & E_ECAP_STATUS_PWM_CONTINUES)) {
			/* update pwm config, continuous mode */
			if (NULL != g_pwm_info) {
				axera_ecap_setup_pwm(g_pwm_info);
			}
		}
	} else {
		/* update pwm config, continuous mode */
		if (NULL != g_pwm_info) {
			axera_ecap_setup_pwm(g_pwm_info);
		}
	}
	return 0;
}

static int axera_ecap_setup_run(u32 enable)
{
	u32 reg;
	u32 irq_unmask;

	if (0U == enable) {
		axera_ecap_clear_irq();
		//writel(0x0fff0fff, ECAP_REG_ECAP_INT_MASK + ECAP_BASE_ADDR);	/* mask all capture and pwm irq */
		//writel(0x0fff0fff, ECAP_REG_ECAP_INT_CLR + ECAP_BASE_ADDR);		/* clear all capture and pwm irq */
		//writel(0x03, ECAP_REG_ECAP_CAP_TIMEOUT_MASK + ECAP_BASE_ADDR);	/* mask all timeout irq */
		//writel(0x03, ECAP_REG_ECAP_CAP_TIMEOUT_CLR + ECAP_BASE_ADDR);	/* clear all timeout irq */
		/* disable ecap */
		writel(0, ECAP_REG_PWM_OE_CTL + ECAP_BASE_ADDR);
		writel(0, ECAP_REG_ECAP_ENABLE + ECAP_BASE_ADDR);
		g_pwm_chs = 0;
		g_ecap_irq_mask = 0;
		g_timeout_status_us = 0;
		g_timeout_data_us = 30000;
		g_pwm_info = NULL;
		g_ecap_status = E_ECAP_STATUS_RUN_STOP;

		return 0;
	}

#ifdef CONFIG_ECAP_AXERA_FPGA_TEST
	g_irq_handle_cnt = -4;
	ax_memset(g_irq_handle_time, 0, sizeof(g_irq_handle_time));
	ax_memset(g_ecap_idx_debug, 0, sizeof(g_ecap_idx_debug));
	if (g_timeout_idx == 1) {
		g_timeout_test = 0;
	} else {
		g_timeout_test = 1;
	}
#endif
	ax_memset(g_buf_idx, 0, sizeof(g_buf_idx));
	ax_memset(g_cap_idx, 0xf, sizeof(g_cap_idx));
	ax_memset(g_ecap_buf, 0, sizeof(g_ecap_buf));

	axera_ecap_clear_irq();
	/* enable pwm and cap ch
	 * bit[0:11]: ecap0~11 pwm enable
	 * bit[16:27]: ecap0~11 capture enable
	 * bit[28]: timer0 enable
	 * bit[29]: timer1 enable */
	if (0 != (g_ecap_status & E_ECAP_STATUS_PAD_DOUBLE)) {
		reg = g_pwm_chs | (g_recv_info->rx_channels << 16);			/* pwm and capture channels */
	} else {
		/* first enable pwm mode when a channel used for TX and RX the same time */
		reg = (g_recv_info->rx_channels & (~g_pwm_chs)) << 16;
		reg |= g_pwm_chs;
	}
	/* config irq mask */
	irq_unmask = (g_pwm_chs | (g_recv_info->rx_channels << 16)) & (~g_ecap_irq_mask);
	writel(~irq_unmask, ECAP_REG_ECAP_INT_MASK + ECAP_BASE_ADDR); /* enable capture and pwm irq */

	/* config timeout */
	if (0 == axera_ecap_setup_timerout(g_timeout_idx, g_timeout_data_us)) {
		writel(0, ECAP_REG_ECAP_CAP_TIMEOUT_MASK + ECAP_BASE_ADDR);	/* enable timeout irq */
		reg |= BITF_TMROUT1_EN_ON | BITF_TMROUT0_EN_ON;				/* enable timer */
	} else {
		printf("ecap setup run failed. timeout config failed!\n");
		return -1;
	}

	g_ecap_status |= E_ECAP_STATUS_RUN_START;

	//axera_ecap_dump_reg();
	writel(g_pwm_chs, ECAP_REG_PWM_OE_CTL + ECAP_BASE_ADDR);		/* enable pwm OE */
	udelay(10);
	//writel((reg & (~g_pwm_chs)), ECAP_REG_ECAP_ENABLE + ECAP_BASE_ADDR);	/* enable cap and timer */
	//udelay(100);
	writel(reg, ECAP_REG_ECAP_ENABLE + ECAP_BASE_ADDR);				/* enable ecap */
	udelay(100);
	//printf("ecap setup run. setup shadow0!\n");
	axera_ecap_setup_shadow(0);										/* update shadow */
	return 0;
}

int axera_ecap_setup(enum ax_ecap_setup_cmd cmd, void *arg)
{
	int ret = -1;
	u32 val;
	u32 channels[AXERA_ECAP_CH_CNT];
	struct ax_ecap_common_info *comm_info = NULL;
	switch (cmd) {
	case E_ECAP_CMD_SETUP_COMM:
		comm_info = (struct ax_ecap_common_info *)arg;
		ret = axera_ecap_setup_pad_mode(comm_info->pad_mode);
		if (ret != 0) {
			return ret;
		}

		ret = axera_ecap_setup_polarity(comm_info->pwm_polarity);
		if (ret != 0) {
			return ret;
		}

		ret = axera_ecap_setup_cap_mode(comm_info->cap_mode);
		if (ret != 0) {
			return ret;
		}

		axera_ecap_setup_cap_switch_sel(comm_info->cap_switch_mode);

		if (comm_info->timer_idx == 1) {
			g_timeout_idx = 1;
		} else {
			g_timeout_idx = 0;
		}

		if (comm_info->data_timeout_us > 0) {
			g_timeout_data_us = comm_info->data_timeout_us;
		}
		if (comm_info->status_timeout_us > 0) {
			g_timeout_status_us = comm_info->status_timeout_us;
		}

		break;
	case E_ECAP_CMD_SETUP_PWM:
		if (0 != (g_ecap_status & E_ECAP_STATUS_PWM_CONTINUES)) {
			printf("ecap setup:can't setup pwm,now is continuous mode already! \n");
			return -EINVAL;
		}
		g_pwm_info = (struct ax_ecap_pwm_info *)arg;
		ret = axera_ecap_setup_pwm(g_pwm_info);
		if (ret != 0) {
			return ret;
		}
		if (g_pwm_info->tx_mask == 1) { /* mask tx irq about this CHs */
			g_ecap_irq_mask |= g_pwm_info->tx_channels;
		}

		if (0 != (g_ecap_status & E_ECAP_STATUS_PWM_SIGNAL)) { /* signal mode */
			g_pwm_info = NULL;
		}
		break;
	case E_ECAP_CMD_SETUP_RECV:
		g_recv_info = (struct ax_ecap_recv_info *)arg;
		if (g_recv_info == NULL) {
			printf("ecap setup:recv info is NULL! \n");
			return -EINVAL;
		}
		/* Mask rx irq, if need */
		if (g_recv_info->rx_mask > ECAP_IRQ_MASK_MAX_CNT) {
			/* bit[0:11]: ch0~11*/
			g_ecap_irq_mask |= (g_recv_info->rx_channels << 16);
			g_recv_info->rx_mask = 0;
		}
		/* config rx irq num mask */
		val = axera_ecap_get_chx(g_recv_info->rx_channels, channels); /* check which channels used,and config irq num mask */
		if (val > 0) {
			while (val > 0) {
				val--;
				/* config rx irq num mask */
				ret = axera_ecap_setup_irqnum_mask(channels[val], E_ECAP_IRQ_MASK_CAP, g_recv_info->rx_mask);
				if (ret != 0) {
					return ret;
				}
				/* config capture update point */
				axera_ecap_setup_cap_update_sel(channels[val], g_timeout_idx);
			}
		}
		break;
	case E_ECAP_CMD_SETUP_RUN:
		val = *(u32*)arg;
		axera_ecap_setup_run(val);
		break;
	default:
		break;
	}

	return 0;
}

/* check which channels valid. */
static inline u32 axera_ecap_get_chx(u32 chx_check, u32 *chx)
{
	u16 i = 0;
	u16 temp = 0;
	u32 num = 0;

	temp = (u16)chx_check;
	for (i = 0; i < AXERA_ECAP_CH_CNT; i++) {
		if ((temp & 0x01) != 0) {
			chx[num++] = i;
		}
		temp >>= 1;
	}

	return num;
}

unsigned int axera_ecap_get_timervalue(u32 timer_idx)
{
	if (0 == timer_idx) {
		return (readl(ECAP_REG_TMROUT0_VALUE + ECAP_BASE_ADDR));
	} else {
		return (readl(ECAP_REG_TMROUT1_VALUE + ECAP_BASE_ADDR));
	}
}

static void axera_ecap_capture_last(u32 cap_chs, u32 timeout_us)
{
	u32 value;
	u32 times = 0;
	u32 cap_idx = 0;
	u32 cap_val = 0;
	u32 channels[AXERA_ECAP_CH_CNT];

CAPTURE_LAST:
	value = axera_ecap_get_chx(cap_chs, channels); /* check which channels's capture */
	while (value > 0) {
		value--;

		cap_idx = readl(ECAP_REG_ECAPN_CAP_INDEX(channels[value]) + ECAP_BASE_ADDR);
		//printf("cap last,idx[%d] idx-reg[%d]\n",g_cap_idx[channels[value]], cap_idx);
#if 0
		/* read the last index value and compare with the saved value
	 	* if not equal, an overflow has occurred */
		if (cap_idx >= g_cap_idx[channels[value]]) {
			if (g_buf_idx[channels[value]] > 0) {
				cap_val = readl(ECAP_REG_ECAPN_CAP_TMRX(channels[value], g_cap_idx[channels[value]]) + ECAP_BASE_ADDR);
				if (cap_val != g_ecap_buf[channels[value]][g_buf_idx[channels[value]]]) {
					printf("ecap capture last: rx overflow!\n");
					g_cap_idx[channels[value]] = cap_idx;	/* discard unread data */
					g_buf_idx[channels[value]] = 0;			/* start at first again */
					return;
				}
			}
		}
#endif

		/* read data */
		while (g_cap_idx[channels[value]] != cap_idx ) {
			g_cap_idx[channels[value]] = (g_cap_idx[channels[value]] + 1) % 8; /* index */

			cap_val = readl(ECAP_REG_ECAPN_CAP_TMRX(channels[value], g_cap_idx[channels[value]]) + ECAP_BASE_ADDR);
			/* save data */
			g_buf_idx[channels[value]] += 1;		/* index */
			g_ecap_buf[channels[value]][g_buf_idx[channels[value]]] = cap_val;
			g_ecap_buf[channels[value]][0] += 1;	/* length of data */
		}
	}
	if (timeout_us > 0) {
		if (times * 200 > timeout_us) {
			return;
		}
		times++;
		udelay(200);
		goto CAPTURE_LAST;
	}
}

static inline void axera_ecap_measurement_over(void)
{
	u32 i;
	/* read last data info */
	if (g_recv_info != NULL) {
		axera_ecap_capture_last(g_recv_info->rx_channels, 0);
	}

	//printf("ecap over ch0 index:%d d1:%x \n",readl(ECAP_REG_ECAPN_CAP_INDEX(0) + ECAP_BASE_ADDR),readl(ECAP_REG_ECAPN_CAP_TMRX(0, 1) + ECAP_BASE_ADDR));
	axera_ecap_setup_run(0);	/* disable ecap */
	if (g_recv_info != NULL) {
		for (i = 0; i < AXERA_ECAP_CH_CNT; i++) {
			if (g_ecap_buf[i][0] > 0) {
				ax_memcpy(&g_recv_info->rxbuf[i * g_recv_info->rxbuf_size], &g_ecap_buf[i], sizeof(g_ecap_buf[i]));
				//printf("ecap over rx len:%d data0:0x%x \n",g_ecap_buf[i][0],g_ecap_buf[i][1]);
				g_ecap_buf[i][0] = 0;			/* clear data buf length */
			}
		}

		if (g_recv_info->callback != NULL) {
			g_recv_info->callback();
		}
		g_recv_info = NULL;
	}
#ifdef CONFIG_ECAP_AXERA_FPGA_TEST
	//printf("ecap over irq cnt:time%d tx%d rx%d \n\n", g_irq_timeout_cnt, g_irq_tx_cnt, g_irq_rx_cnt);
	g_irq_timeout_cnt = 0;
	g_irq_tx_cnt = 0;
	g_irq_rx_cnt = 0;

	//axera_ecap_test();
	/*printf("ecap over irq handle time: \n");
	for (i=0;i<=g_irq_handle_cnt+3;i++) {
		printf("[%d]:%d ", i, g_irq_handle_time[i]);
		if (i%4 == 3) {
			printf("\n");
			printf("idx val:%d \n",g_ecap_idx_debug[i-1]);
		}
	}
	printf("\n\n");*/
#endif
}

static inline void axera_ecap_irq_handle_timeout(void)
{
	u32 value;

#ifdef CONFIG_ECAP_AXERA_FPGA_TEST
	g_irq_timeout_cnt++;
	g_irq_handle_time[g_irq_handle_cnt + 3] = axera_ecap_get_timervalue(g_timeout_test);
#endif
	if (0 >= g_timeout_status_us) {
		/* Measurement is over */
		axera_ecap_measurement_over();
	} else {
		if (g_timeout_idx == 1) {
			value = axera_ecap_get_timervalue(0);
		} else {
			value = axera_ecap_get_timervalue(1);
		}
		if ((value / COUNT_PER_USEC) >= (g_timeout_data_us + g_timeout_status_us)) {
			/* Measurement is over */
			axera_ecap_measurement_over();
		}
	}
}

static inline void axera_ecap_irq_handle_pwm(u32 pwm_chs)
{
	u32 value;
	u32 sw_ch = 0;

	if (0 != (g_ecap_status & E_ECAP_STATUS_PWM_CONTINUES)) {
		axera_ecap_setup_shadow(1);											/* update shadow continuous mode */
	} else {
		/* switch mode to capture in SW-SWITCH mode */
		if ((0 != (g_ecap_status & E_ECAP_STATUS_PAD_SIGNAL)) &&
				(0 != (g_ecap_status & E_ECAP_STATUS_CAP_SWITCH_SW))) {
			sw_ch = pwm_chs & 0xfff;

			value = readl(ECAP_REG_ECAP_ENABLE + ECAP_BASE_ADDR) & (~sw_ch);/* diasble pwm mode */
			value |= (sw_ch << 16);
			writel(value, ECAP_REG_ECAP_ENABLE + ECAP_BASE_ADDR);			/* switch to capture */
		}
		/* update capture mode for uss status info */
		if (0 != (g_ecap_status & E_ECAP_STATUS_POLARITY_HIGH)) {
			axera_ecap_setup_cap_mode(E_ECAP_CAP_MODE_PULSE_LOW);
		} else {
			axera_ecap_setup_cap_mode(E_ECAP_CAP_MODE_PULSE_HIGH);
		}
	}

#ifdef CONFIG_ECAP_AXERA_FPGA_TEST
	g_irq_handle_time[g_irq_handle_cnt + 1] = axera_ecap_get_timervalue(g_timeout_test);
#endif
}

static inline void axera_ecap_irq_handle_capture(u32 cap_chs)
{
	u32 value;
	u32 cap_idx = 0;
	u32 cap_val = 0;
	u32 channels[AXERA_ECAP_CH_CNT];

	value = axera_ecap_get_chx((cap_chs >> 16), channels); /* check which channels's capture irq */

	while (value > 0) {
		value--;
		cap_idx = readl(ECAP_REG_ECAPN_CAP_INDEX(channels[value]) + ECAP_BASE_ADDR);
#ifdef CONFIG_ECAP_AXERA_FPGA_TEST
		g_ecap_idx_debug[g_irq_handle_cnt+2] = cap_idx;
#endif
		/* read the last index value and compare with the saved value
	 	* if not equal, an overflow has occurred */
#if 0
		if (cap_idx >= g_cap_idx[channels[value]]) {
			if (g_buf_idx[channels[value]] > 0) {
				cap_val = readl(ECAP_REG_ECAPN_CAP_TMRX(channels[value], g_cap_idx[channels[value]]) + ECAP_BASE_ADDR);
				if (cap_val != g_ecap_buf[channels[value]][g_buf_idx[channels[value]]]) {
					printf("ecap irq: rx overflow!\n");
					g_cap_idx[channels[value]] = cap_idx;	/* discard unread data */
					g_buf_idx[channels[value]] = 0;			/* start at first again */
					return;
				}
			}
		}
#endif

		/* read data */
		while (g_cap_idx[channels[value]] != cap_idx ) {
			g_cap_idx[channels[value]] = (g_cap_idx[channels[value]] + 1) % 8; /* index */

			cap_val = readl(ECAP_REG_ECAPN_CAP_TMRX(channels[value], g_cap_idx[channels[value]]) + ECAP_BASE_ADDR);
			/* save data */
			g_buf_idx[channels[value]] += 1;		/* index */
			g_ecap_buf[channels[value]][g_buf_idx[channels[value]]] = cap_val;
			g_ecap_buf[channels[value]][0] += 1;	/* length of data */
		}
	}
#ifdef CONFIG_ECAP_AXERA_FPGA_TEST
	g_irq_handle_time[g_irq_handle_cnt + 2] = axera_ecap_get_timervalue(g_timeout_test);
#endif
}

static void axera_ecap_irq_handle(void)
{
	u32 reg;

#ifdef CONFIG_ECAP_AXERA_FPGA_TEST
	g_irq_handle_cnt += 4;
	g_irq_handle_time[g_irq_handle_cnt + 0] = axera_ecap_get_timervalue(g_timeout_test);
#endif

	/* pwm irq or capture irq */
	reg = readl(ECAP_REG_ECAP_INT_STS + ECAP_BASE_ADDR);
	if (reg != 0U) {
		writel(reg, ECAP_REG_ECAP_INT_CLR + ECAP_BASE_ADDR);	/* clear irq */

#ifdef CONFIG_ECAP_AXERA_FPGA_TEST
		if ((reg & 0xfff) != 0) {	/* pwm output irq */
			g_irq_tx_cnt++;
		}
#endif
		/* pwm output irq */
		if ((reg & 0xfff) != 0) {
			/* PWM output IRQ,switch to capture mode which user need, when sw single pad mode */
			axera_ecap_irq_handle_pwm(reg);
		}

		if (((reg >> 16) & 0xfff) != 0) {	/* pwm capture irq */
#ifdef CONFIG_ECAP_AXERA_FPGA_TEST
			g_irq_rx_cnt++;
#endif
			axera_ecap_irq_handle_capture(reg);
		}
	}

	/* timeout irq */
	reg = readl(ECAP_REG_ECAP_CAP_TIMEOUT_STS + ECAP_BASE_ADDR);
	if (reg != 0) {
		writel(reg, ECAP_REG_ECAP_CAP_TIMEOUT_CLR + ECAP_BASE_ADDR);	/* clear irq */
		axera_ecap_irq_handle_timeout();
	}

	return;
}

int axera_ecap_init(void)
{
#ifdef CONFIG_ECAP_AXERA_FPGA_TEST
	u32 reg;

	reg = readl(ECAP_CLK_RST_BASE_ADDR + 0x124);
	reg &= ~(BIT(1) | BIT(2));						//all rst release
	writel(reg, ECAP_CLK_RST_BASE_ADDR + 0x124);

	reg = readl(ECAP_CLK_RST_BASE_ADDR + 0x40);
	reg |= (BIT(23) | BIT(24));						//pclk and core enable
	writel(reg, ECAP_CLK_RST_BASE_ADDR + 0x40);

	reg = readl(ECAP_CLK_RST_BASE_ADDR + 0x20);
	reg |= BIT(11);									//8M clk enable
	writel(reg, ECAP_CLK_RST_BASE_ADDR + 0x20);
#endif	/* CONFIG_ECAP_AXERA_FPGA_TEST */

	request_irq(ECAP_IRQ_INDEX, axera_ecap_irq_handle);
	enable_irq(ECAP_IRQ_INDEX);

	return 0;
}

int axera_ecap_deinit(void)
{
	u32 reg;
	disable_irq(ECAP_IRQ_INDEX);
	axera_ecap_setup_run(0);

	reg = readl(ECAP_CLK_RST_BASE_ADDR + 0x124);
	reg |= (BIT(1) | BIT(2));			//all rst
	writel(reg, ECAP_CLK_RST_BASE_ADDR + 0x124);

	return 0;
}

void axera_ecap_test(void)
{
	u32 i;
	if (g_recv_info != NULL) {
		for (i = 0; i < g_recv_info->rxbuf_cnt; i++) {
			g_ecap_buf[i][0] = 3;
			g_ecap_buf[i][1] = 345;
			g_ecap_buf[i][2] = 567;
			g_ecap_buf[i][3] = 789;
			ax_memcpy(&g_recv_info->rxbuf[i * g_recv_info->rxbuf_size], &g_ecap_buf[i], sizeof(g_ecap_buf[i]));
		}
		//printf("axera ecap buf size%d %d\n",g_recv_info->rxbuf_cnt,g_recv_info->rxbuf_size);

		if (g_recv_info->callback != NULL) {
			g_recv_info->callback();
		}
	}

}
