#include "axlpwm.h"
#include "pinmux.h"
#include "printf.h"
#include "irqchip.h"

#define LPWM_IRQ_IDX							(76)

#define SEN_CLKRST_BASE             			(0x11001000)
#define SEN_CLKRST_CLK_OFFSET       			(0x40)
#define SEN_CLKRST_RST_OFFSET       			(0x120)

#define LPWM_REG_HW_TRIG_PHASE 					(0x00)
#define LPWM_REG_HW_TRIG_SET 0x04
#define LPWM_REG_HW_TRIG_CLR 0x08

#define LPWM_REG_SW_TRIG_SRC 0x0C

#define LPWM_REG_LPWM_OUT_EN 0x10
#define LPWM_REG_LPWM_OUT_EN_SET 0x14
#define LPWM_REG_LPWM_OUT_EN_CLR 0x18

#define LPWM_REG_LPWM_OUT_0_BASE 0x1C
#define LPWM_REG_LPWM_OUT_1_BASE 0x58
#define LPWM_REG_LPWM_OUT_2_BASE 0x94
#define LPWM_REG_LPWM_OUT_3_BASE 0xD0
#define LPWM_REG_LPWM_OUT_4_BASE 0x10C
#define LPWM_REG_LPWM_OUT_5_BASE 0x148
#define LPWM_REG_LPWM_OUT_6_BASE 0x184
#define LPWM_REG_LPWM_OUT_7_BASE 0x1C0
#define LPWM_REG_LPWM_OUT_8_BASE 0x1FC
#define LPWM_REG_LPWM_OUT_9_BASE 0x238
#define LPWM_REG_LPWM_OUT_10_BASE 0x274
#define LPWM_REG_LPWM_OUT_11_BASE 0x2B0

#define LPWM_REG_LPWM_OUT_X_CTRL_OFFSET 0x00
#define LPWM_REG_LPWM_OUT_X_CTRL_SET_OFFSET 0x04
#define LPWM_REG_LPWM_OUT_X_CTRL_CLR_OFFSET 0x08
#define LPWM_REG_LPWM_OUT_X_TRIG_SEL_OFFSET 0x0C
#define LPWM_REG_LPWM_OUT_X_TRIG_SEL_SET_OFFSET 0x10
#define LPWM_REG_LPWM_OUT_X_TRIG_SEL_CLR_OFFSET 0x14
#define LPWM_REG_LPWM_OUT_X_HCNT_OFFSET 0x18
#define LPWM_REG_LPWM_OUT_X_LCNT_OFFSET 0x1C
#define LPWM_REG_LPWM_OUT_X_NUM_OFFSET 0x20
#define LPWM_REG_LPWM_OUT_X_OFFSET_OFFSET 0x24
#define LPWM_REG_LPWM_OUT_X_MAX_TH_OFFSET 0x28
#define LPWM_REG_LPWM_OUT_X_MIN_TH_OFFSET 0x2C
#define LPWM_REG_LPWM_OUT_X_TRIG_TH_OFFSET 0x30
#define LPWM_REG_LPWM_OUT_X_TRIG_CNT_OFFSET 0x34
#define LPWM_REG_LPWM_OUT_X_TRIG_NUM_OFFSET 0x38

#define LPWM_REG_LPWM_ERR_INT_STS 0x2EC
#define LPWM_REG_LPWM_ERR_INT_RAW 0x2F0
#define LPWM_REG_LPWM_ERR_INT_CLR 0x2F4
#define LPWM_REG_LPWM_ERR_INT_MSK 0x2F8
#define LPWM_REG_LPWM_ERR_INT_MSK_SET 0x2FC
#define LPWM_REG_LPWM_ERR_INT_MSK_CLR 0x300

#define LPWM_REG_LPWM_TRIG_INT_STS 0x304
#define LPWM_REG_LPWM_TRIG_INT_RAW 0x308
#define LPWM_REG_LPWM_TRIG_INT_CLR 0x30C
#define LPWM_REG_LPWM_TRIG_INT_MSK 0x310
#define LPWM_REG_LPWM_TRIG_INT_MSK_SET 0x314
#define LPWM_REG_LPWM_TRIG_INT_MSK_CLR 0x318

#define LPWM_REG_LPWM_TRIG_TIMEOUT_INT_STS 0x31C
#define LPWM_REG_LPWM_TRIG_TIMEOUT_INT_RAW 0x320
#define LPWM_REG_LPWM_TRIG_TIMEOUT_INT_CLR 0x324
#define LPWM_REG_LPWM_TRIG_TIMEOUT_INT_MSK 0x328
#define LPWM_REG_LPWM_TRIG_TIMEOUT_INT_MSK_SET 0x32C
#define LPWM_REG_LPWM_TRIG_TIMEOUT_INT_MSK_CLR 0x330

#define LPWM_REG_LPWM_OUT_COMPLETE_STS 0x334
#define LPWM_REG_LPWM_OUT_COMPLETE_RAW 0x338
#define LPWM_REG_LPWM_OUT_COMPLETE_CLR 0x33C
#define LPWM_REG_LPWM_OUT_COMPLETE_MSK 0x340
#define LPWM_REG_LPWM_OUT_COMPLETE_MSK_SET 0x344
#define LPWM_REG_LPWM_OUT_COMPLETE_MSK_CLR 0x348

#define LPWM_SW_SOURCE0_INDEX		(0)
#define LPWM_SW_SOURCE1_INDEX		(1)
#define LPWM_SW_SOURCE2_INDEX		(2)
#define LPWM_SW_SOURCE3_INDEX		(3)
#define LPWM_SW_SOURCE4_INDEX		(4)
#define LPWM_SW_SOURCE5_INDEX		(5)
#define LPWM_SW_SOURCE6_INDEX		(6)
#define LPWM_SW_SOURCE7_INDEX		(7)
#define LPWM_SW_SOURCE8_INDEX		(8)
#define LPWM_SW_SOURCE9_INDEX		(9)
#define LPWM_SW_SOURCE10_INDEX		(10)
#define LPWM_SW_SOURCE11_INDEX		(11)

#define LPWM_HW_ISP_STIMER_INDEX		(0)
#define LPWM_HW_SAFETY_EMAC_INDEX		(1)
#define LPWM_HW_SAFETY_STIMER_INDEX		(2)
#define LPWM_HW_EMAC_INDEX				(3)
#define LPWM_HW_GPIO3_A19_INDEX			(4)
#define LPWM_HW_GPIO4_A16_INDEX			(5)
#define LPWM_HW_INNER_CHAN_0_INDEX		(6)

#define LPWM_BASE_ADDR                  (0x11002000)

#define LPWM_INPUT_MAIN_FREQ            (24000000ULL)

#define LPWM_US_TO_HZ(x) ((x) * LPWM_INPUT_MAIN_FREQ / 1000000ULL)
#define LPWM_MS_TO_HZ(x) LPWM_US_TO_HZ((x) * 1000ULL)
#define LPWM_S_TO_HZ(x) LPWM_MS_TO_HZ((x) * 1000ULL)

#define LPWM_HZ_TO_US(x) ((x) * 1000000ULL / LPWM_INPUT_MAIN_FREQ)
#define LPWM_HZ_TO_MS(x) LPWM_HZ_TO_US((x) * 1000ULL)
#define LPWM_HZ_TO_S(x) LPWM_HZ_TO_MS((x) * 1000ULL)

typedef struct ax_lpwm_chan_dev {
    const uint32_t addr_offset;
	AX_LPWM_CHN_ATTR_T ch_cfg;
} ax_lpwm_chan_dev_t;

static ax_lpwm_chan_dev_t sLpwmDevice[AX_LPWM_CHN_NUM] = {
    {
        .addr_offset = LPWM_REG_LPWM_OUT_0_BASE,
    },
    {
        .addr_offset = LPWM_REG_LPWM_OUT_1_BASE,
    },
    {
        .addr_offset = LPWM_REG_LPWM_OUT_2_BASE,
    },
    {
        .addr_offset = LPWM_REG_LPWM_OUT_3_BASE,
    },
    {
        .addr_offset = LPWM_REG_LPWM_OUT_4_BASE,
    },
    {
        .addr_offset = LPWM_REG_LPWM_OUT_5_BASE,
    },
    {
        .addr_offset = LPWM_REG_LPWM_OUT_6_BASE,
    },
    {
        .addr_offset = LPWM_REG_LPWM_OUT_7_BASE,
    },
    {
        .addr_offset = LPWM_REG_LPWM_OUT_8_BASE,
    }
};

static inline void lpwm_writel(uint32_t addr, uint32_t value)
{
	writel(value, LPWM_BASE_ADDR + addr);
}

static inline uint32_t lpwm_readl(uint32_t addr)
{
	return readl(LPWM_BASE_ADDR + addr);
}

static AX_LPWM_STATUS_CALLBACK_T ax_user_cb = NULL;

void axlpwm_register_user_cb(AX_LPWM_STATUS_CALLBACK_T cb){
	ax_user_cb = cb;
}

int lpwm_disable_channel(const AX_LPWM_CHN_ATTR_T *cfg)
{
	uint32_t val;

	if(cfg->nCHn >= AX_LPWM_CHN_NUM){
		return -1;
	}

	val = lpwm_readl(LPWM_REG_LPWM_OUT_EN);
	val &= ~BIT(cfg->nCHn);
	lpwm_writel(LPWM_REG_LPWM_OUT_EN, val);

	val = lpwm_readl(LPWM_REG_HW_TRIG_PHASE);
	val &= ~(cfg->tTriggerConfig.TriggerValidPhase);
	lpwm_writel(LPWM_REG_HW_TRIG_PHASE, val);

	// disable interrupt
	val = lpwm_readl(LPWM_REG_LPWM_ERR_INT_MSK);
	val |= BIT(cfg->nCHn);
	lpwm_writel(LPWM_REG_LPWM_ERR_INT_MSK, val);

	val = lpwm_readl(LPWM_REG_LPWM_TRIG_INT_MSK);
	val |= BIT(cfg->nCHn);
	lpwm_writel(LPWM_REG_LPWM_TRIG_INT_MSK, val);

	val = lpwm_readl(LPWM_REG_LPWM_TRIG_TIMEOUT_INT_MSK);
	val |= BIT(cfg->nCHn);
	lpwm_writel(LPWM_REG_LPWM_TRIG_TIMEOUT_INT_MSK, val);

	val = lpwm_readl(LPWM_REG_LPWM_OUT_COMPLETE_MSK);
	val |= BIT(cfg->nCHn);
	lpwm_writel(LPWM_REG_LPWM_OUT_COMPLETE_MSK, val);

	// clear interrupt
	val = lpwm_readl(LPWM_REG_LPWM_ERR_INT_STS);
	val &= ~BIT(cfg->nCHn);
	lpwm_writel(LPWM_REG_LPWM_ERR_INT_STS, val);

	val = lpwm_readl(LPWM_REG_LPWM_TRIG_INT_STS);
	val &= ~BIT(cfg->nCHn);
	lpwm_writel(LPWM_REG_LPWM_TRIG_INT_STS, val);

	val = lpwm_readl(LPWM_REG_LPWM_TRIG_TIMEOUT_INT_STS);
	val &= ~BIT(cfg->nCHn);
	lpwm_writel(LPWM_REG_LPWM_TRIG_TIMEOUT_INT_STS, val);

	val = lpwm_readl(LPWM_REG_LPWM_OUT_COMPLETE_STS);
	val &= ~BIT(cfg->nCHn);
	lpwm_writel(LPWM_REG_LPWM_OUT_COMPLETE_STS, val);
	return 0;
}

int lpwm_config_channel(const AX_LPWM_CHN_ATTR_T * cfg)
{
	uint32_t next_trigger_time = 0;
	uint32_t ctrl = 0;
	uint32_t val = 0;
	uint32_t trig_source = 0;
	if(cfg->nCHn >= AX_LPWM_CHN_NUM){
		return -1;
	}
	trig_source = cfg->tTriggerConfig.TriggerSource;
	val = lpwm_readl(LPWM_REG_HW_TRIG_PHASE);
	val |= cfg->tTriggerConfig.TriggerValidPhase;
	lpwm_writel(LPWM_REG_HW_TRIG_PHASE, val);

	ctrl = (cfg->nTriggerSkipNum & 0x1FFFFFFUL) << 4;
	if (cfg->eOutputValidPhase == AX_LPWM_OUTPUT_VALID_PHASE_LOW) {
		ctrl |= BIT(0);
	}

	if (cfg->eOutputMode == AX_LPWM_OUTPUT_MODE_NORMAL) {
		ctrl |= BIT(1);
	}

	lpwm_writel(sLpwmDevice[cfg->nCHn].addr_offset + LPWM_REG_LPWM_OUT_X_CTRL_OFFSET, ctrl);

	lpwm_writel(sLpwmDevice[cfg->nCHn].addr_offset + LPWM_REG_LPWM_OUT_X_TRIG_SEL_OFFSET,
								trig_source & AX_LPWM_TRIGGER_SOURCE_MASK);

	lpwm_writel(sLpwmDevice[cfg->nCHn].addr_offset +
		    LPWM_REG_LPWM_OUT_X_HCNT_OFFSET, LPWM_US_TO_HZ(cfg->nOutputValidFristLevelTime));

	lpwm_writel(sLpwmDevice[cfg->nCHn].addr_offset +
		    LPWM_REG_LPWM_OUT_X_LCNT_OFFSET, LPWM_US_TO_HZ(cfg->nOutputValidTwoLevelTime));

	lpwm_writel(sLpwmDevice[cfg->nCHn].addr_offset + LPWM_REG_LPWM_OUT_X_NUM_OFFSET, cfg->nOutputRepeatNum);

	lpwm_writel(sLpwmDevice[cfg->nCHn].addr_offset +
		    LPWM_REG_LPWM_OUT_X_OFFSET_OFFSET, LPWM_US_TO_HZ(cfg->nOutputOffset));

	next_trigger_time = cfg->nOutputRepeatNum *
	    (cfg->nOutputValidFristLevelTime + cfg->nOutputValidTwoLevelTime) + cfg->nOutputOffset;

	lpwm_writel(sLpwmDevice[cfg->nCHn].addr_offset + LPWM_REG_LPWM_OUT_X_MAX_TH_OFFSET,
		    LPWM_US_TO_HZ(next_trigger_time + cfg->nTriggerPeriodThresholdMax));

	lpwm_writel(sLpwmDevice[cfg->nCHn].addr_offset + LPWM_REG_LPWM_OUT_X_MIN_TH_OFFSET,
		    LPWM_US_TO_HZ(next_trigger_time - cfg->nTriggerPeriodThresholdMin));

	lpwm_writel(sLpwmDevice[cfg->nCHn].addr_offset + LPWM_REG_LPWM_OUT_X_TRIG_TH_OFFSET,
		LPWM_US_TO_HZ(cfg->nTimeoutThreshold));
	return 0;
}

int lpwm_enable_channel(const AX_LPWM_CHN_ATTR_T * cfg)
{
	uint32_t val = 0;
	uint32_t trig_source = 0;

	if(cfg->nCHn >= AX_LPWM_CHN_NUM){
		return -1;
	}

	val = lpwm_readl(LPWM_REG_LPWM_ERR_INT_MSK);
	val &= ~BIT(cfg->nCHn);
	lpwm_writel(LPWM_REG_LPWM_ERR_INT_MSK, val);

	val = lpwm_readl(LPWM_REG_LPWM_TRIG_INT_MSK);
	val &= ~BIT(cfg->nCHn);
	lpwm_writel(LPWM_REG_LPWM_TRIG_INT_MSK, val);

	val = lpwm_readl(LPWM_REG_LPWM_TRIG_TIMEOUT_INT_MSK);
	val &= ~BIT(cfg->nCHn);
	lpwm_writel(LPWM_REG_LPWM_TRIG_TIMEOUT_INT_MSK, val);

	val = lpwm_readl(LPWM_REG_LPWM_OUT_COMPLETE_MSK);
	val &= ~BIT(cfg->nCHn);
	lpwm_writel(LPWM_REG_LPWM_OUT_COMPLETE_MSK, val);

	val = lpwm_readl(LPWM_REG_LPWM_OUT_EN);
	val |= BIT(cfg->nCHn);
	lpwm_writel(LPWM_REG_LPWM_OUT_EN, val);

	trig_source = cfg->tTriggerConfig.TriggerSource;
	trig_source = (trig_source >> 16) & 0x1ff;

	/* software method trigger */
	lpwm_writel(LPWM_REG_SW_TRIG_SRC, trig_source);

	return 0;
}

static void axlpwm_interrupt_handler(int irqno, void* parameter){
	int i = 0;
	//uint32_t trig_cnt = 0;
	//uint32_t trig_period = 0;
	uint32_t err_int = 0;
	uint32_t normal_int = 0;
	uint32_t timeout_int = 0;
	uint32_t complete_int = 0;
	int flag = 0;
	AX_LPWM_TRIGGER_STATUS_T status = {0};
	err_int = lpwm_readl(LPWM_REG_LPWM_ERR_INT_STS);
	normal_int = lpwm_readl(LPWM_REG_LPWM_TRIG_INT_STS);
	timeout_int = lpwm_readl(LPWM_REG_LPWM_TRIG_TIMEOUT_INT_STS);
	complete_int = lpwm_readl(LPWM_REG_LPWM_OUT_COMPLETE_STS);
	for (i = 0; i < AX_LPWM_CHN_NUM; i++) {
		flag = 0;
		if ((err_int & BIT(i)) || (err_int & BIT(i + 16))) {
			lpwm_writel(LPWM_REG_LPWM_ERR_INT_CLR, BIT(i));
			status.nIntStatus[i].TrigErrIntStatus = err_int;
			flag++;
		}

		if ((complete_int & BIT(i)) || (complete_int & BIT(i + 16))) {
			lpwm_writel(LPWM_REG_LPWM_OUT_COMPLETE_CLR, BIT(i));
			status.nIntStatus[i].TrigCompleteIntStatus = complete_int;
			flag++;
		}

		if (normal_int & BIT(i)) {
			lpwm_writel(LPWM_REG_LPWM_TRIG_INT_CLR, BIT(i));
			status.nIntStatus[i].TrigNormalIntStatus = normal_int;
			flag++;
		}
		if (timeout_int & BIT(i)) {
			lpwm_writel(LPWM_REG_LPWM_TRIG_TIMEOUT_INT_CLR, BIT(i));
			status.nIntStatus[i].TrigTimeoutIntStatus = timeout_int;
			flag++;
		}
		if(0 != flag){
			status.nTriggerPeriod[i] = LPWM_HZ_TO_US(lpwm_readl(sLpwmDevice[i].addr_offset + LPWM_REG_LPWM_OUT_X_TRIG_CNT_OFFSET));
			status.nTriggerNum[i] = lpwm_readl(sLpwmDevice[i].addr_offset + LPWM_REG_LPWM_OUT_X_TRIG_NUM_OFFSET);
		}
	}
	/* call user callback func to inform user */
	if (ax_user_cb) {
		ax_user_cb(&status);
	}
}

void ax_lpwm_hw_initial(void)
{
    u32 value = 0;
    value = readl(SEN_CLKRST_BASE +
				 SEN_CLKRST_CLK_OFFSET);
	value |= BIT(9) | BIT(8);
	writel(value, SEN_CLKRST_BASE +
					 SEN_CLKRST_CLK_OFFSET);

    value = readl(SEN_CLKRST_BASE +
				    SEN_CLKRST_RST_OFFSET);
	value &= ~(BIT(9) | BIT(8));
	writel(value, SEN_CLKRST_BASE + SEN_CLKRST_RST_OFFSET);

	lpwm_writel(LPWM_REG_LPWM_ERR_INT_MSK, 0xFFF);
	lpwm_writel(LPWM_REG_LPWM_TRIG_INT_MSK, 0xFFF);
	lpwm_writel(LPWM_REG_LPWM_TRIG_TIMEOUT_INT_MSK, 0xFFF);
	lpwm_writel(LPWM_REG_LPWM_OUT_COMPLETE_MSK, 0xFFF);

	/* irq initial */
    request_irq(LPWM_IRQ_IDX, axlpwm_interrupt_handler);
    enable_irq(LPWM_IRQ_IDX);
}

int ax_lpwm_pinmux_config(int chan_idx, PIN_PULL_TYPE pin_pull, PIN_SCHMIT_CTRL schmit, PIN_DRIVE_STRENGTH strength) {
	PIN_FUNC_SEL funsel = PIN_FUNC_SEL_MODE1;
	PIN_NAME_INDEX idx = PIN_NAME_INDEX_MAX;
	if((pin_pull >= PIN_PULL_TYPE_MAX)
			||(schmit >= PIN_SCHMIT_CTRL_MAX)
			||(strength >= PIN_DRIVE_STRENGTH_MAX)){
		return -1;
	}

	switch(chan_idx){
		case 0:
			idx = pin_gpio0_a00;
			break;
		case 1:
			idx = pin_gpio0_a01;
			break;
		case 2:
			idx = pin_gpio0_a02;
			break;
		case 3:
			idx = pin_gpio0_a03;
			break;
		case 4:
			idx = pin_gpio0_a04;
			break;
		case 5:
			idx = pin_gpio0_a05;
			break;
		case 6:
			idx = pin_gpio0_a06;
			break;
		case 7:
			idx = pin_gpio0_a07;
			break;
		case 8:
			idx = pin_gpio0_a08;
			break;
		default:
			return -1;
	}

	pin_pinmux_config(idx, funsel, pin_pull,
											schmit, strength);
	return 0;
}

//mcu pps in
int GPIO3_A19_pinmux_config(PIN_PULL_TYPE pin_pull, PIN_SCHMIT_CTRL schmit, PIN_DRIVE_STRENGTH strength) {
	PIN_FUNC_SEL funsel;
	PIN_NAME_INDEX idx;
	if((pin_pull >= PIN_PULL_TYPE_MAX)
			||(schmit >= PIN_SCHMIT_CTRL_MAX)
			||(strength >= PIN_DRIVE_STRENGTH_MAX)){
		return -1;
	}

	idx = pin_mcu_rstn_out;
	funsel = PIN_FUNC_SEL_MODE0;

	pin_pinmux_config(idx, funsel, pin_pull,
											schmit, strength);
	return 0;
}

//imu pps in
int GPIO4_A16_pinmux_config(PIN_PULL_TYPE pin_pull, PIN_SCHMIT_CTRL schmit, PIN_DRIVE_STRENGTH strength) {
	PIN_FUNC_SEL funsel;
	PIN_NAME_INDEX idx;
	if((pin_pull >= PIN_PULL_TYPE_MAX)
			||(schmit >= PIN_SCHMIT_CTRL_MAX)
			||(strength >= PIN_DRIVE_STRENGTH_MAX)){
		return -1;
	}

	idx = pin_gpio4_a16;
	funsel = PIN_FUNC_SEL_MODE0;

	pin_pinmux_config(idx, funsel, pin_pull,
											schmit, strength);
	return 0;
}



int ax_lpwm_irq_enable(int chan, int irq_index){
	if((chan < 0)||(chan >= AX_LPWM_CHN_NUM)){
		return -1;
	}
	switch(irq_index){
		case AX_NORMAL_IRQ:
			lpwm_writel(LPWM_REG_LPWM_TRIG_INT_MSK_CLR, BIT(chan));
			break;
		case AX_TIMEOUT_IRQ:
			lpwm_writel(LPWM_REG_LPWM_TRIG_TIMEOUT_INT_MSK_CLR, BIT(chan));
			break;
		case AX_COMPLETE_IRQ:
			lpwm_writel(LPWM_REG_LPWM_OUT_COMPLETE_MSK_CLR, BIT(chan));
			break;
		case AX_ERR_IRQ:
			lpwm_writel(LPWM_REG_LPWM_ERR_INT_MSK_CLR, BIT(chan));
			break;
		default:
			return -1;
	}

	return 0;
}

int ax_lpwm_irq_disable(int chan, int irq_index){
	if((chan < 0)||(chan >= AX_LPWM_CHN_NUM)){
		return -1;
	}

	switch(irq_index){
		case AX_NORMAL_IRQ:
			lpwm_writel(LPWM_REG_LPWM_TRIG_INT_MSK_SET, BIT(chan));
			break;
		case AX_TIMEOUT_IRQ:
			lpwm_writel(LPWM_REG_LPWM_TRIG_TIMEOUT_INT_MSK_SET, BIT(chan));
			break;
		case AX_COMPLETE_IRQ:
			lpwm_writel(LPWM_REG_LPWM_OUT_COMPLETE_MSK_SET, BIT(chan));
			break;
		case AX_ERR_IRQ:
			lpwm_writel(LPWM_REG_LPWM_ERR_INT_MSK_SET, BIT(chan));
			break;
		default:
			return -1;
	}

	return 0;
}

