#include "cmn.h"
#include "timer.h"
#include "irqchip.h"
#include "fusa.h"
#include "printf.h"
#include "Diag.h"
#include "Diag_Cfg.h"

#define ECM_BASE 0x554000
#define NR_ECMS 1024

#define FAULT_A_INDEX                     0x0
#define FAULT_B_INDEX                     0x204
#define FAULT_A_INFO0                     0x4
#define FAULT_B_INFO0                     0x208
#define CHAN0_CTRL                        0x408
#define CORRECTABLE_ERR_MASK_SHIFT        0
#define CORRECTABLE_ERR_CLEAR_SHIFT       1
#define CORRECTABLE_ERR_FAULT_SEL_SHIFT   2
#define UNCORRECTABLE_ERR_MASK_SHIFT      3
#define UNCORRECTABLE_ERR_CLEAR_SHIFT     4
#define UNCORRECTABLE_ERR_FAULT_SEL_SHIFT 5
#define INJECT_ERR_ENABLE_SHIFT           6
#define INJECT_ERR_MASK_SHIFT             7
#define INJECT_ERR_CLEAR_SHIFT            8
#define INJECT_ERR_FAULT_SEL_SHIFT        9
#define CORRECTABLE_COUNTER_SEL_SHIFT     10

#define CORRECTABLE_COUNTER_OPEN_SHIFT    0
#define OVER_CORRECT_ERR_MASK_SHIFT       1
#define OVER_CORRECT_ERR_CLR_SHIFT        2
#define OVER_CORRECT_ERR_FAULT_SEL_SHIFT  3
#define CORRECT_THRESHOLD                 4
#define CORRECT_THRESHOLD_MASK            0x2f

struct ecm_hardware_info {
    u32 base;
    u32 fault_a_irq;
    u32 fault_b_irq;
};

struct ecm_hardware_info ecm_hd_info;

static inline void ecm_writel(u32 value, u32 offset)
{
#if (CDD_ECM_STL == STD_ON)
    Ecm_Stl_Wrback_Check(ecm_hd_info.base + offset, value);
#else
    writel(value, ecm_hd_info.base + offset);
#endif
}

static inline u32 ecm_readl(u32 offset)
{
    return readl(ecm_hd_info.base + offset);
}

void ecm_fault_inject(u32 hw_code)
{
    u32 data;
    u32 chan = hw_code;
    if (chan == 0) {
        return;
    }
    data = ecm_readl(CHAN0_CTRL + chan * 4);
    ecm_writel(data | BIT(INJECT_ERR_ENABLE_SHIFT), CHAN0_CTRL + chan * 4);
    ecm_writel(data & ~BIT(INJECT_ERR_ENABLE_SHIFT), CHAN0_CTRL + chan * 4);
}

static void ecm_fault_mask_set(u32 hw_irq, u32 mask)
{
    u32 chan, data, index;

    chan = hw_irq / 2;

    data = ecm_readl(CHAN0_CTRL + chan * 4);
    if (chan == 0) {
        index = OVER_CORRECT_ERR_MASK_SHIFT;
    } else {
        index = hw_irq % 2 ? UNCORRECTABLE_ERR_MASK_SHIFT : CORRECTABLE_ERR_MASK_SHIFT;
    }
    if (mask)
        data &= ~BIT(index);
    else
        data |= BIT(index);
    ecm_writel(data, CHAN0_CTRL + chan * 4);
}

static void ecm_irq_mask(u32 hw_irq)
{
    ecm_fault_mask_set(hw_irq, 1);
}

static void ecm_irq_unmask(u32 hw_irq)
{
    ecm_fault_mask_set(hw_irq, 0);
}

static void ecm_fault_clear(u32 hw_irq)
{
    u32 chan, data, index;

    chan = hw_irq / 2;

    data = ecm_readl(CHAN0_CTRL + chan * 4);
    if (chan == 0) {
        index = OVER_CORRECT_ERR_CLR_SHIFT;
    } else {
        index = hw_irq % 2 ? UNCORRECTABLE_ERR_CLEAR_SHIFT : CORRECTABLE_ERR_CLEAR_SHIFT;
    }
    data |= BIT(index);
    data |= BIT(INJECT_ERR_CLEAR_SHIFT);
    data &= ~BIT(INJECT_ERR_ENABLE_SHIFT);
    ecm_writel(data, CHAN0_CTRL + chan * 4);
    data &= ~BIT(INJECT_ERR_CLEAR_SHIFT);
    data &= ~BIT(index);
    ecm_writel(data, CHAN0_CTRL + chan * 4);
}

static void ecm_set_fault_ab(u32 hw_irq, u32 fault_ab)
{
    u32 chan, data, index;

    chan = hw_irq / 2;

    data = ecm_readl(CHAN0_CTRL + chan * 4);
    if (chan == 0) {
        index = OVER_CORRECT_ERR_FAULT_SEL_SHIFT;
        data |= BIT(CORRECTABLE_COUNTER_OPEN_SHIFT);
    } else {
        index = hw_irq % 2 ? UNCORRECTABLE_ERR_FAULT_SEL_SHIFT : CORRECTABLE_ERR_FAULT_SEL_SHIFT;
        data &= ~BIT(INJECT_ERR_FAULT_SEL_SHIFT);
        data |= BIT(INJECT_ERR_MASK_SHIFT);
    }
    data &= ~BIT(index);
    data |= fault_ab << index;
    ecm_writel(data, CHAN0_CTRL + chan * 4);
}

/* ===================================  interrupt  ======================================================== */

static struct {
    fusa_handler_t handler;
    void *pdata;
} s_ecm_info[NR_ECMS * 2];

static void ecm_fault_handler(u32 fault_base, u32 fault_index)
{
    u32 reg_addr;
    u32 data, pos, chan_base, chan, i;

    printf("fault_index: 0x%x\n", fault_index);

    while (fault_index != 0) {
        pos = ffs32(fault_index);
        if (pos == 0)
            break;
        /*
         * because bit0 -> chn0 - chn31 ==== 1bit -> 32chan
         * info0 -> chan0 - chn7 === 1info -> 8chan
         * so 1bit -> 4info
        */
        reg_addr = fault_base + (pos - 1) * 4 * 4;
        chan_base = (pos - 1) * 32;
        // read info
        for (i = 0; i < 4; i++) {
            chan = chan_base + i * 8;
            data = ecm_readl((reg_addr + i * 4));
            while (data) {
                if (data & BIT(2)) {
                    data = data | BIT(0) | BIT(1);
                }
                if (data & BIT(0)) {
                    if (s_ecm_info[chan * 2].handler) {
                        ecm_irq_mask(chan * 2);
                        s_ecm_info[chan * 2].handler(chan * 2, s_ecm_info[chan * 2].pdata);
                        ecm_fault_clear(chan * 2);
                        ecm_irq_unmask(chan * 2);
                    } else {
                        printf("error: ecm %d is not handler!\n", chan * 2);
                    }
                }
                if (data & BIT(1)) {
                    if (s_ecm_info[chan * 2 + 1].handler) {
                        ecm_irq_mask(chan * 2 + 1);
                        s_ecm_info[chan * 2 + 1].handler(chan * 2 + 1, s_ecm_info[chan * 2 + 1].pdata);
                        ecm_fault_clear(chan * 2 + 1);
                        ecm_irq_unmask(chan * 2 + 1);
                    } else {
                        printf("error: ecm %d is not handler!\n", chan * 2 + 1);
                    }
                }
                data = data >> 4;
                chan++;
            }
        }

        fault_index &= ~(1ULL << (pos - 1));
    }
}

static int ecm_fault_a_irq_handler(int hw_code, void *pdata)
{
    ecm_fault_handler(FAULT_A_INFO0, ecm_readl(FAULT_A_INDEX));

    return 0;
}

static int ecm_fault_b_irq_handler(int hw_code, void *pdata)
{
    ecm_fault_handler(FAULT_B_INFO0, ecm_readl(FAULT_B_INDEX));

    return 0;
}

void request_ecm(int hw_code, int uncorrectable, int fault_ab, fusa_handler_t handler, void *pdata)
{
    ecm_set_fault_ab(hw_code * 2 + uncorrectable, fault_ab);
    s_ecm_info[hw_code * 2 + uncorrectable].handler = handler;
    s_ecm_info[hw_code * 2 + uncorrectable].pdata = pdata;
    ecm_irq_unmask(hw_code * 2 + uncorrectable);
}

void free_ecm(int hw_code, int uncorrectable)
{
    ecm_irq_mask(hw_code * 2 + uncorrectable);
    s_ecm_info[hw_code * 2 + uncorrectable].handler = NULL;
    s_ecm_info[hw_code * 2 + uncorrectable].pdata = NULL;
}

static int ecm_default_handler(int hw_code, void *pdata)
{
	printf("ecm chan %d:%d not have handler\n", hw_code / 2, hw_code % 2);
	return 0;
}

void ecm_init(void)
{
    ecm_hd_info.base = ECM_BASE;

    request_fcu(ECM_FAULT_A_IRQ, ecm_fault_a_irq_handler, NULL);
    request_fcu(ECM_FAULT_B_IRQ, ecm_fault_b_irq_handler, NULL);
    for (int i = 0; i < NR_ECMS; i++) {
        request_ecm(i, 0, 0, ecm_default_handler, NULL);
        request_ecm(i, 1, 0, ecm_default_handler, NULL);
    }
#if (CDD_ECM_STL == STD_ON)
    Ecm_StlInit(ecm_hd_info.base);
#endif
}

void ecm_debounce_init(u32 enable, u32 threshold)
{
    u32 data;

    data = ecm_readl(CHAN0_CTRL);
    if (enable)
        data |= BIT(CORRECTABLE_COUNTER_OPEN_SHIFT);
    else
        data &= ~BIT(CORRECTABLE_COUNTER_OPEN_SHIFT);
    data &= (CORRECT_THRESHOLD_MASK << CORRECT_THRESHOLD);
    data |= (threshold << CORRECT_THRESHOLD);
    ecm_writel(data, CHAN0_CTRL);

}

void ecm_fault_debounce_set(u32 hw_irq, u32 enable)
{
    u32 chan, data;

    chan = hw_irq;

    data = ecm_readl(CHAN0_CTRL + chan * 4);
    if (chan == 0) {
        return ;
    }
    if (enable)
        data |= BIT(CORRECTABLE_COUNTER_SEL_SHIFT);
    else
        data &= ~BIT(CORRECTABLE_COUNTER_SEL_SHIFT);
    ecm_writel(data, CHAN0_CTRL + chan * 4);
}
