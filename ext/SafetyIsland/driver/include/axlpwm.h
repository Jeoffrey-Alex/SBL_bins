#ifndef AX_LPWM_H
#define AX_LPWM_H

#include "cmn.h"
#include "pinmux.h"

#define AX_LPWM_CHN_NUM (9)
#define AX_LPWM_TRIGGER_SOURCE_MASK (0x1FF007F)

typedef enum {
	AX_LPWM_HW_TRIGGER_SOURCE_ISP_TIMER1 = 0,
	AX_LPWM_HW_TRIGGER_SOURCE_SAFETY_EMAC,
	AX_LPWM_HW_TRIGGER_SOURCE_SAFETY_TIMER0,
	AX_LPWM_HW_TRIGGER_SOURCE_EMAC,
	AX_LPWM_HW_TRIGGER_SOURCE_GPIO3_A19,
	AX_LPWM_HW_TRIGGER_SOURCE_GPIO4_A16,
	AX_LPWM_HW_TRIGGER_SOURCE_INNER_CHANNEL_0,
	AX_LPWM_SW_TRIGGER_SOURCE_CHANNEL_0 = 16,
	AX_LPWM_SW_TRIGGER_SOURCE_CHANNEL_1,
	AX_LPWM_SW_TRIGGER_SOURCE_CHANNEL_2,
	AX_LPWM_SW_TRIGGER_SOURCE_CHANNEL_3,
	AX_LPWM_SW_TRIGGER_SOURCE_CHANNEL_4,
	AX_LPWM_SW_TRIGGER_SOURCE_CHANNEL_5,
	AX_LPWM_SW_TRIGGER_SOURCE_CHANNEL_6,
	AX_LPWM_SW_TRIGGER_SOURCE_CHANNEL_7,
	AX_LPWM_SW_TRIGGER_SOURCE_CHANNEL_8,
	AX_LPWM_TRIGGER_SOURCE_BUTT
} AX_LPWM_TRIGGER_SOURCE_E;

#define AX_LPWM_HW_TRIGGER_ISP_TIMER1_VALID_RISING_EDGE       (0<<0)
#define AX_LPWM_HW_TRIGGER_ISP_TIMER1_VALID_FALLING_EDGE      (1<<0)
#define AX_LPWM_HW_TRIGGER_SAFETY_EMAC_VALID_RISING_EDGE      (0<<1)
#define AX_LPWM_HW_TRIGGER_SAFETY_EMAC_VALID_FALLING_EDGE     (1<<1)
#define AX_LPWM_HW_TRIGGER_SAFETY_TIMER0_VALID_RISING_EDGE    (0<<2)
#define AX_LPWM_HW_TRIGGER_SAFETY_TIMER0_VALID_FALLING_EDGE   (1<<2)
#define AX_LPWM_HW_TRIGGER_EMAC_VALID_RISING_EDGE             (0<<3)
#define AX_LPWM_HW_TRIGGER_EMAC_VALID_FALLING_EDGE            (1<<3)
#define AX_LPWM_HW_TRIGGER_GPIO3_A19_VALID_RISING_EDGE        (0<<4)
#define AX_LPWM_HW_TRIGGER_GPIO3_A19_VALID_FALLING_EDGE       (1<<4)
#define AX_LPWM_HW_TRIGGER_GPIO4_A16_VALID_RISING_EDGE        (0<<5)
#define AX_LPWM_HW_TRIGGER_GPIO4_A16_VALID_FALLING_EDGE       (1<<5)
#define AX_LPWM_HW_TRIGGER_INNER_CHANNEL_0_VALID_RISING_EDGE  (0<<6)
#define AX_LPWM_HW_TRIGGER_INNER_CHANNEL_0_VALID_FALLING_EDGE (1<<6)

typedef enum {
	AX_LPWM_OUTPUT_MODE_CONTINUOUS,
	AX_LPWM_OUTPUT_MODE_NORMAL,
	AX_LPWM_OUTPUT_MODE_BUTT
} AX_LPWM_OUTPUT_MODE_E;

typedef enum {
	AX_LPWM_OUTPUT_VALID_PHASE_HIGH,
	AX_LPWM_OUTPUT_VALID_PHASE_LOW,
	AX_LPWM_OUTPUT_VALID_PHASE_BUTT
} AX_LPWM_OUTPUT_VALID_PHASE_E;

typedef enum{
    AX_NORMAL_IRQ,
    AX_TIMEOUT_IRQ,
    AX_COMPLETE_IRQ,
    AX_ERR_IRQ,
}AX_LPWM_IRQ_TYPE;

typedef struct {
	uint32_t TrigErrIntStatus;
	uint32_t TrigNormalIntStatus;
	uint32_t TrigTimeoutIntStatus;
	uint32_t TrigCompleteIntStatus;
} AX_INT_STATUS_T;

typedef struct {
	AX_INT_STATUS_T nIntStatus[AX_LPWM_CHN_NUM];
	uint32_t nTriggerPeriod[AX_LPWM_CHN_NUM];
	uint32_t nTriggerNum[AX_LPWM_CHN_NUM];
} AX_LPWM_TRIGGER_STATUS_T;

typedef void (*AX_LPWM_STATUS_CALLBACK_T)(AX_LPWM_TRIGGER_STATUS_T *status);

typedef struct {
	uint32_t TriggerSource;
	uint32_t TriggerValidPhase;
} AX_LPWM_TRIGGER_CONFIG_T;

typedef struct {
	/* in */
	uint32_t nCHn;
	AX_LPWM_TRIGGER_CONFIG_T tTriggerConfig;
	uint32_t nTriggerSkipNum;
	uint32_t nTimeoutThreshold;	/* in us */
	/* out */
	uint32_t nOutputOffset;	/* in us */
	AX_LPWM_OUTPUT_MODE_E eOutputMode;
	AX_LPWM_OUTPUT_VALID_PHASE_E eOutputValidPhase;
	uint32_t nOutputValidFristLevelTime;	/* in us */
	uint32_t nOutputValidTwoLevelTime;	/* in us */
	uint32_t nOutputRepeatNum;
	uint32_t nTriggerPeriodThresholdMin;	/* in us */
	uint32_t nTriggerPeriodThresholdMax;	/* in us */
} AX_LPWM_CHN_ATTR_T;

void axlpwm_register_user_cb(AX_LPWM_STATUS_CALLBACK_T cb);
int lpwm_disable_channel(const AX_LPWM_CHN_ATTR_T *cfg);
int lpwm_config_channel(const AX_LPWM_CHN_ATTR_T * cfg);
int lpwm_enable_channel(const AX_LPWM_CHN_ATTR_T * cfg);
void ax_lpwm_hw_initial(void);
int ax_lpwm_irq_enable(int chan, int irq_index);
int ax_lpwm_irq_disable(int chan, int irq_index);

int GPIO4_A16_pinmux_config(PIN_PULL_TYPE pin_pull, PIN_SCHMIT_CTRL schmit, PIN_DRIVE_STRENGTH strength);
int GPIO3_A19_pinmux_config(PIN_PULL_TYPE pin_pull, PIN_SCHMIT_CTRL schmit, PIN_DRIVE_STRENGTH strength);
int ax_lpwm_pinmux_config(int chan_idx, PIN_PULL_TYPE pin_pull, PIN_SCHMIT_CTRL schmit, PIN_DRIVE_STRENGTH strength);


#endif