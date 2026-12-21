#ifndef __AXERA_ECAP_H__
#define __AXERA_ECAP_H__

#define ECAP_IRQ_MASK_MAX_CNT 	7
#define ECAP_PWM_CFG_MAX_CNT 	8
#define ECAP_TIMEOUT_MAX_VAL 	0x1fffffU
#define ECAP_PULSE_H_MAX_VAL	0xffffU
#define ECAP_PULSE_L_MAX_VAL	0xffffU
#define AXERA_ECAP_CH_CNT		12

enum ax_ecap_setup_cmd {
	E_ECAP_CMD_SETUP_COMM = 0,
	E_ECAP_CMD_SETUP_PWM,
	E_ECAP_CMD_SETUP_CAP,
	E_ECAP_CMD_SETUP_RECV,
	E_ECAP_CMD_SETUP_RUN,
	E_ECAP_CMD_SETUP_MAX,
};

enum ax_ecap_status {
	E_ECAP_STATUS_RUN_STOP = 0x0000,
	E_ECAP_STATUS_RUN_START = 0x0001,
	E_ECAP_STATUS_RUN_START_DATA = 0x0002,
	E_ECAP_STATUS_RUN_START_STATUS = 0x0004,
	E_ECAP_STATUS_PAD_SIGNAL = 0x0008,			/* one io used for tx/rx */
	E_ECAP_STATUS_PAD_DOUBLE = 0x0010,			/* two io used for tx and rx */
	E_ECAP_STATUS_POLARITY_LOW = 0x0020,		/* default polarity low */
	E_ECAP_STATUS_POLARITY_HIGH = 0x0040,		/* default polarity high */
	E_ECAP_STATUS_CAP_SWITCH_SW = 0x0080,		/* capture mode switch by SW */
	E_ECAP_STATUS_CAP_SWITCH_HW = 0x0100,		/* capture mode switch by HW */
	E_ECAP_STATUS_PWM_SIGNAL = 0x0200,			/* signal pwm output mode */
	E_ECAP_STATUS_PWM_CONTINUES = 0x0400,		/* continues pwm output mode */
	E_ECAP_STATUS_MAX,
};

enum ax_ecap_ch {
	E_ECAP_CH_0 = 0,
	E_ECAP_CH_1,
	E_ECAP_CH_2,
	E_ECAP_CH_3,
	E_ECAP_CH_4,
	E_ECAP_CH_5,
	E_ECAP_CH_6,
	E_ECAP_CH_7,
	E_ECAP_CH_8,
	E_ECAP_CH_9,
	E_ECAP_CH_10,
	E_ECAP_CH_11,
	E_ECAP_CH_MAX,
};

enum ax_ecap_pad_mode {
	E_ECAP_PAD_MODE_SIGNAL = 0,			/* one pad used for TX/RX */
	E_ECAP_PAD_MODE_DOUBLE,				/* two pad used for TX/RX */
	E_ECAP_PAD_MODE_MAX,
};

enum ax_ecap_cap_mode {
	E_ECAP_CAP_MODE_SIGNAL_RISING = 0,	/* Capture at rising edge when receive pwm */
	E_ECAP_CAP_MODE_SIGNAL_FALLING,		/* Capture at falling edge when receive pwm */
	E_ECAP_CAP_MODE_DOUBLE_EDGE,		/* Capture at all edge when receive pwm */
	E_ECAP_CAP_MODE_PULSE_LOW,			/* Capture low level pulse time when receive pwm */
	E_ECAP_CAP_MODE_PULSE_HIGH,			/* Capture high level pulse time when receive pwm */
	E_ECAP_CAP_MODE_MAX,
};

enum ax_ecap_pwm_polarity {
	E_ECAP_PWM_POLARITY_LOW = 0,		/* Low level idle */
	E_ECAP_PWM_POLARITY_HIGH,			/* High level idle*/
	E_ECAP_PWM_POLARITY_MAX,
};

enum ax_ecap_cap_switch_mode {
	E_ECAP_CAP_SWITCH_MODE_SW =0,		/* capture mode switch by SW */
	E_ECAP_CAP_SWITCH_MODE_HW,			/* capture mode switch by HW */
	E_ECAP_CAP_SWITCH_MODE_MAX,
};

enum ax_ecap_irq_mask {
	E_ECAP_IRQ_MASK_CAP = 0,
	E_ECAP_IRQ_MASK_PWM,
	E_ECAP_IRQ_MASK_TIMEOUT,
	E_ECAP_IRQ_MASK_MAX,
};

struct ax_ecap_common_info {
	enum ax_ecap_pad_mode pad_mode;					/* pad mode */
	enum ax_ecap_pwm_polarity pwm_polarity;			/* polarity mode */
	enum ax_ecap_cap_mode cap_mode;					/* capture mode */
	enum ax_ecap_cap_switch_mode cap_switch_mode;	/* capture switch mode */
	u32 timer_idx;									/* which timer used for timeout */
	u32 data_timeout_us;							/* timeout time of data */
	u32 status_timeout_us;							/* timeout time of status */
};

struct ax_ecap_pwm_info {
	u32 tx_channels;				/* which channels used for pwm output */
	u32 tx_mask;					/* mask tx irq */
	u32 pwm_cycle_num;				/* all cycle times[1~96], ecap pwm work in continues mode when this value greater than 8 */
	u32 *period_us;					/* pwm period time in us,support 8 parameter a group */
	u32 *pulse_us;					/* low level pulse time when polarity mode is high, high level time when polarity low */
};

struct ax_ecap_recv_info {
	u32 rx_channels;				/* which channels used for capture */
	u32 rx_mask;					/* mask number of rx irq [0~ECAP_IRQ_MASK_MAX_CNT] */
	u32 rxbuf_cnt;					/* count of rxbuf[] */
	u32 rxbuf_size;					/* size of rxbuf[0] */
	u32 *rxbuf;						/* data and status rxbuf */
	void (*callback) (void);		/* callback func */
};

void axera_ecap_test(void);
unsigned int axera_ecap_get_timervalue(u32 timer_idx);
int axera_ecap_setup(enum ax_ecap_setup_cmd cmd, void *arg);
int axera_ecap_init(void);
int axera_ecap_deinit(void);

#endif
