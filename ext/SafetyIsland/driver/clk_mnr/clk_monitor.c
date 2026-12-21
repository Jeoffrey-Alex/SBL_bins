#include "cmn.h"
#include "common_spl.h"
#include "timer.h"
#include "irqchip.h"
#include "fusa.h"
#include "printf.h"


#define SAMPLE_RATE  24000000
#define MONITOR_RATE 25000000
#define USEC_PER_SEC 1000000L
#define SAFETY_CLK_MNR_IRQ  107
#define MAIN_CLK_MNR_IRQ  63
#define SAMPLE_CNT_MIX 10


#define MONITOR_CTRL                0x0
#define SAMPLE_THRESHOLD            0x4
#define MONITOR_THRESHOLD           0x8
#define DEBOUNCE_CTRL               0xC
#define MONITOR_STATUS              0x10
#define INT_MASK                    0x14
#define INT_CLR                     0x18
#define INT_RAW                     0x1C
#define INT_STA                     0x20
#define MONITOR_CLOCK_DOMAIN        0x24
#define MONITOR_ENABLE              0x28
#define MONITOR_SCLK_STATE          0x2C

#define MNR_EN                      0
#define MONITOR_CNT_HIGH_OFFSET     16
#define MONITOR_CNT_LOW_OFFSET      0
#define DEBOUNCE_MODE_OFFSET        4
#define DEBOUNCE_NUM_OFFSET         0
#define MONITOR_CNT_OVERFLOW_OFFSET 0

#define SAMPLE_CNT_TH_MASK          0XFFFF

struct clk_mnr_hardware_info {
    u32 base;
    u32 irq;
    u32 sample_clk;
    u32 overflow_num;
    u32 error_num;
};

struct clk_mnr_hardware_info clk_mnr_hd_info;

static inline void clk_mnr_writel(u32 value, u32 offset)
{
    writel(value, clk_mnr_hd_info.base + offset);
}

static inline u32 clk_mnr_readl(u32 offset)
{
    return readl(clk_mnr_hd_info.base + offset);
}

static int clk_mnr_cfg_with_margin(u32 sample_cnt, u32 rate, int low_margin, int high_margin,
                u32 debounce_mode, u32 debounce_num)
{
    int monitor_cnt;
    int margin;

    // TODO: do_div
    if ((sample_cnt > SAMPLE_CNT_TH_MASK) | (sample_cnt < SAMPLE_CNT_MIX)) {
        printf("period us config error!\n");
        return -1;
    }
    if (clk_mnr_hd_info.sample_clk < rate) {
        monitor_cnt = (u32)((float)rate / (float)clk_mnr_hd_info.sample_clk * sample_cnt);
        margin = rate / clk_mnr_hd_info.sample_clk;
    } else {
        monitor_cnt = sample_cnt / (clk_mnr_hd_info.sample_clk / rate);
        margin = clk_mnr_hd_info.sample_clk / rate;
    }
    if (rate % clk_mnr_hd_info.sample_clk || clk_mnr_hd_info.sample_clk % rate)
        margin += 1;
    margin = 2 * margin;
    if ((monitor_cnt < (margin + low_margin)) 
        || ((monitor_cnt + (margin + high_margin)) > SAMPLE_CNT_TH_MASK)) {
        printf("clk monitor Out of range, monitor_cnt: 0x%x margin: 0x%x\n", monitor_cnt, margin);
        return -1;
    }

    clk_mnr_writel(0, MONITOR_CTRL);
    clk_mnr_writel(sample_cnt, SAMPLE_THRESHOLD);
    clk_mnr_writel(((monitor_cnt - margin + low_margin) << MONITOR_CNT_LOW_OFFSET)
                   | ((monitor_cnt + margin + high_margin) << MONITOR_CNT_HIGH_OFFSET),
                   MONITOR_THRESHOLD);

    clk_mnr_writel(debounce_num << DEBOUNCE_NUM_OFFSET
                   | debounce_mode << DEBOUNCE_MODE_OFFSET,
                   DEBOUNCE_CTRL);

    clk_mnr_writel(0xFFFF, INT_MASK);
    return 0;
}

static void clk_mnr_mask(u32 enable)
{
    if (enable) {
        clk_mnr_writel(0, INT_MASK);
    } else {
        clk_mnr_writel(1, INT_MASK);
    }
}

void clk_mnr_wait_idle(void)
{
    while(clk_mnr_readl(MONITOR_SCLK_STATE));
}

void clk_mnr_enable(u32 enable)
{
    if (enable) {
        clk_mnr_writel(1, MONITOR_ENABLE);
        clk_mnr_writel(BIT(MNR_EN), MONITOR_CTRL);
    } else {
        clk_mnr_writel(0, MONITOR_CTRL);
        clk_mnr_wait_idle();
        clk_mnr_writel(0, MONITOR_ENABLE);
    }
}

void clk_mnr_cfg(u32 rate, u32 debounce_mode, u32 debounce_num)
{
    u32 sample_cnt;

    if (SAMPLE_RATE > rate)
        sample_cnt = SAMPLE_RATE / rate;
    else
        sample_cnt = rate / SAMPLE_RATE;
    sample_cnt = SAMPLE_CNT_TH_MASK / (sample_cnt * 2);

    clk_mnr_cfg_with_margin(sample_cnt, rate, 0, 0, debounce_mode, debounce_num);
    clk_mnr_enable(1);
}

static int clk_mnr_fcu_handler(int hw_code, void *pdata)
{
    u32 int_status = clk_mnr_readl(INT_STA);

    if (int_status == 0) {
        printf("clk monitor interrupt error\n");
        return 0;
    }

    //printf("clk_mnr_fcu_handler\n");

    clk_mnr_hd_info.error_num++;
    if (clk_mnr_readl(MONITOR_STATUS) & BIT(MONITOR_CNT_OVERFLOW_OFFSET)) {
        clk_mnr_hd_info.overflow_num++;
        //printf("clk_mnr_fcu_handler\n");
    }
    clk_mnr_writel(0, MONITOR_ENABLE);
    clk_mnr_writel(0, MONITOR_CLOCK_DOMAIN);
    clk_mnr_writel(1, MONITOR_CLOCK_DOMAIN);
    clk_mnr_writel(0x1, INT_CLR);

    return 0;
}

static int clk_mnr_base_test(void)
{
    u32 error_num;
    clk_mnr_enable(0);
    error_num = clk_mnr_hd_info.error_num;
    clk_mnr_cfg(MONITOR_RATE, 0, 1);
    mdelay(100);
    clk_mnr_enable(0);
    return clk_mnr_hd_info.error_num != error_num;
}

static int clk_mnr_monitor_threshold_test(void)
{
    u32 error_num;
    clk_mnr_enable(0);
    error_num = clk_mnr_hd_info.error_num;
    clk_mnr_cfg_with_margin(10000, MONITOR_RATE, 0, 0, 0, 1);
    clk_mnr_enable(1);
    mdelay(100);
    clk_mnr_enable(0);
    if (clk_mnr_hd_info.error_num != error_num) {
        printf("clk monitor threshold error\n");
        return -1;
    }

    error_num = clk_mnr_hd_info.error_num;
    clk_mnr_cfg_with_margin(10000, MONITOR_RATE, 1000, 1000, 0, 1);
    clk_mnr_enable(1);
    mdelay(100);
    clk_mnr_enable(0);

    return clk_mnr_hd_info.error_num == error_num;
}

static int clk_mnr_cycle_cfg_test(void)
{
    u32 error_num;
    clk_mnr_enable(0);
    error_num = clk_mnr_hd_info.error_num;
    clk_mnr_cfg_with_margin(10000, MONITOR_RATE, 0, 0, 0, 1);
    clk_mnr_enable(1);
    mdelay(100);
    clk_mnr_enable(0);
    if (clk_mnr_hd_info.error_num != error_num) {
        printf("clk monitor cycle cfg error\n");
        return -1;
    }

    clk_mnr_enable(0);
    error_num = clk_mnr_hd_info.error_num;
    clk_mnr_cfg_with_margin(13456, MONITOR_RATE, 0, 0, 0, 1);
    clk_mnr_enable(1);
    mdelay(100);
    clk_mnr_enable(0);

    return clk_mnr_hd_info.error_num != error_num;
}

static int clk_mnr_int_trig_test(void)
{
    u32 error_num;

    clk_mnr_enable(0);
    error_num = clk_mnr_hd_info.error_num;
    clk_mnr_cfg_with_margin(10000, 20000000, 0, 0, 0, 1);
    clk_mnr_enable(1);
    mdelay(100);
    clk_mnr_enable(0);

    return clk_mnr_hd_info.error_num == error_num;
}

static int clk_mnr_int_mask_test(void)
{
    u32 error_num;

    clk_mnr_enable(0);
    error_num = clk_mnr_hd_info.error_num;
    clk_mnr_cfg_with_margin(10000, 20000000, 0, 0, 0, 1);
    clk_mnr_mask(1);
    clk_mnr_enable(1);
    mdelay(100);
    clk_mnr_enable(0);

    return clk_mnr_hd_info.error_num != error_num;
}

static int clk_mnr_debounce_num_test(void)
{
    u32 error_num;

    clk_mnr_enable(0);
    error_num = clk_mnr_hd_info.error_num;
    clk_mnr_cfg_with_margin(30000, 20000000, 0, 0, 0, 1);
    clk_mnr_enable(1);
    mdelay(10);
    clk_mnr_enable(0);
    if (clk_mnr_hd_info.error_num == error_num) {
        printf("clk monitor debounce num: 1 test error\n");
        return -1;
    }

    clk_mnr_enable(0);
    error_num = clk_mnr_hd_info.error_num;
    clk_mnr_cfg_with_margin(30000, 20000000, 0, 0, 0, 15);
    clk_mnr_enable(1);
    mdelay(10);
    if (clk_mnr_hd_info.error_num != error_num) {
        printf("clk monitor debounce num: 16 test error\n");
        return -1;
    }
    mdelay(100);
    clk_mnr_enable(0);

    return clk_mnr_hd_info.error_num == error_num;
}

static int clk_mnr_debounce_continious_mode_test(void)
{
    u32 error_num;

    clk_mnr_enable(0);
    error_num = clk_mnr_hd_info.error_num;
    clk_mnr_cfg_with_margin(30000, 20000000, 0, 0, 1, 15);
    clk_mnr_enable(1);
    mdelay(100);
    clk_mnr_enable(0);

    return clk_mnr_hd_info.error_num == error_num;
}

static int clk_mnr_overflow_test(void)
{
    u32 overflow_num;

    clk_mnr_enable(0);
    overflow_num = clk_mnr_hd_info.overflow_num;
    clk_mnr_cfg_with_margin(0xFFFF, MONITOR_RATE, -4000, -4000, 0, 1);


    clk_mnr_enable(1);
    mdelay(100);
    clk_mnr_enable(0);

    return clk_mnr_hd_info.overflow_num == overflow_num;
}

struct test_case {
	const char *name;
	int (*fp)();
};

static struct test_case cases[] = {
	{"clk monitor base clk monitor test", clk_mnr_base_test},
	{"clk monitor monitor threshold test", clk_mnr_monitor_threshold_test},
	{"clk monitor cycle cfg test", clk_mnr_cycle_cfg_test},
	{"clk monitor int trig test", clk_mnr_int_trig_test},
	{"clk monitor int mask test", clk_mnr_int_mask_test},
	{"clk monitor debounce num test", clk_mnr_debounce_num_test},
	{"clk monitor debounce continious mode test", clk_mnr_debounce_continious_mode_test},
	{"clk monitor overflow test", clk_mnr_overflow_test},
};

void clk_mnr_test(void)
{
    int i, ret;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        ret = cases[i].fp();
        printf("[ CASE ] %s is %s\n", cases[i].name, ret ? "Failed" : "Pass");
    }
}

void clk_mnr_init(int base)
{
    u32 data;
    clk_mnr_hd_info.base = base;
    clk_mnr_hd_info.sample_clk = SAMPLE_RATE;

    // RST release must be done before clk is turned on
    data = readl(CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST3);
    data &= ~BIT(24);
    writel(data, CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST3);

    data = readl(CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB3);
    data |= BIT(16);
    writel(data, CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB3);

    data = readl(COMMON_SYS_CLK_RST_BASE + COMMON_SYS_CLK_RST_SW_RST_0);
    data &= ~BIT(30);
    writel(data, COMMON_SYS_CLK_RST_BASE + COMMON_SYS_CLK_RST_SW_RST_0);

    data = readl(COMMON_SYS_CLK_RST_BASE + COMMON_SYS_CLK_RST_CLK_G_EB0);
    data |= BIT(30);
    writel(data, COMMON_SYS_CLK_RST_BASE + COMMON_SYS_CLK_RST_CLK_G_EB0);

    request_fcu(SAFETY_CLK_MNR_IRQ, clk_mnr_fcu_handler, &clk_mnr_hd_info);
    request_fcu(MAIN_CLK_MNR_IRQ, clk_mnr_fcu_handler, &clk_mnr_hd_info);
    // safety clk monitor sel
    writel(BIT(0) | (4 << 1), 0x006CF0F0);
    // main clk monitor sel
    writel(BIT(8) | (6 << 4), 0x06100064);
}
