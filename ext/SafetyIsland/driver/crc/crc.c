#include "cmn.h"
#include "common_spl.h"
#include "timer.h"
#include "irqchip.h"
#include "remap.h"
#include "fusa.h"
#include "crc.h"
#include "Diag_Cfg.h"
#include "printf.h"

#define CALC_TIMEOUT  100
#define CALC_SIZE 8
#define SAFETY_CRC_IRQ 46
#define MAIN_CRC_IRQ 78

#define CRC_BASE 0x552000
#define CRC_MAX_DATA_LEN 512 * 1024 * 1204

#define CRC_CMD_ADDR_LOW_ADDR  0X0
#define CRC_CMD_ADDR_HIGH_ADDR 0XC
#define CRC_ENGINE_CTRL        0X8
#define CRC_RESULT0_L          0XC
#define CRC_RESULT0_H          0X10
#define IRQ_RAW_STA            0X8C
#define IRQ_MASKED_STA         0X90
#define IRQ_MASK               0X94
#define IRQ_CLR                0X98

#define CRC_ENGINE_TRIG        0
#define CRC_CMD_NUM_SHIFT      8
#define AXI_OSTD_NUM_SHIFT     16

struct __attribute__((aligned(8))) crc_desc {
    u32 data_addr_l;
    u32 data_addr_h;
    u32 size : 29;
    u32 crc_algo : 3;
    u32 : 32;
    u32 init_l;
    u32 init_h;
};

struct crc_hardware_info {
    u32 base;
    u32 irq;
    u32 axi_ostd;
    u32 busy;
    u32 cmd_num;
    u64 crc_result_l[16];
    u64 crc_result_h[16];
    struct crc_desc desc[16];
};

char *crc_algo_name[] = {
    "CRC8",
    "CRC8_H2F",
    "CRC16",
    "CRC16_ARC",
    "CRC32",
    "CRC32_P4",
    "CRC64",
    "CRC_ALGO_MAX",
};


struct crc_hardware_info crc_hd_info;

static inline void crc_writel(u32 value, u32 offset)
{
#if (CDD_CRC_STL == STD_ON)
    Crc_Stl_Wrback_Check(crc_hd_info.base + offset, value);
#else
    writel(value, crc_hd_info.base + offset);
#endif
}

static inline u32 crc_readl(u32 offset)
{
    return readl(crc_hd_info.base + offset);
}

static void crc_irq_handler(void);
int hard_crc_calc(enum crc_algo algo, u64 init_value, u64 addr, u32 size, u64 *crc)
{
    u32 i, delay_cnt = 0;

    crc_hd_info.desc[0].data_addr_l = addr & 0xFFFFFFFF;
    crc_hd_info.desc[0].data_addr_h = addr >> 32;
    crc_hd_info.desc[0].crc_algo = algo;
    crc_hd_info.desc[0].size = size - 1;
    crc_hd_info.desc[0].init_l = init_value & 0xFFFFFFFF;
    crc_hd_info.desc[0].init_h = init_value >> 32;

    //printf("cmd_num: %d\n", crc_hd_info.cmd_num);
    for (i = 1; i < crc_hd_info.cmd_num; i++) {
        ax_memcpy(&crc_hd_info.desc[i], &crc_hd_info.desc[0], sizeof(struct crc_desc));
    }

    crc_hd_info.busy = 1;
    crc_writel(0x0, IRQ_MASK);
    crc_writel(((u64 )(uintptr_t)&crc_hd_info.desc[0] & 0xFFFFFFFF), CRC_CMD_ADDR_LOW_ADDR);
    crc_writel((u64 )(uintptr_t)&crc_hd_info.desc[0] >> 32, CRC_CMD_ADDR_HIGH_ADDR);
    crc_writel(crc_hd_info.axi_ostd << AXI_OSTD_NUM_SHIFT
               | crc_hd_info.cmd_num << CRC_CMD_NUM_SHIFT,
               CRC_ENGINE_CTRL);
    crc_writel(crc_hd_info.axi_ostd << AXI_OSTD_NUM_SHIFT
               | crc_hd_info.cmd_num << CRC_CMD_NUM_SHIFT
               | BIT(CRC_ENGINE_TRIG),
               CRC_ENGINE_CTRL);

    while(crc_hd_info.busy && delay_cnt <= 100 * CALC_TIMEOUT * 1000) {
        if (crc_hd_info.base != CRC_BASE) {
            crc_irq_handler();
        }
        mdelay(1);
        delay_cnt++;
    }
    if (!crc_hd_info.busy) {
        *crc = (u64)crc_hd_info.crc_result_l[0] | ((u64)crc_hd_info.crc_result_h[0] << 32);
    } else {
        printf("hard crc calc timeout\n");
    }

    return crc_hd_info.busy;
}

static void crc_irq_handler(void)
{
    u32 pos, int_status = crc_readl(IRQ_MASKED_STA);

    while (int_status != 0) {
        pos = ffs32(int_status);
        if (pos == 0)
            break;
        pos--;
        //printf("crc: 0x%x\n", crc_readl(CRC_RESULT0_L));
        //printf("crc: 0x%x\n", crc_readl(CRC_RESULT0_H));
        crc_hd_info.crc_result_l[pos] = ((u64)crc_readl(CRC_RESULT0_L + 8 * pos));
        crc_hd_info.crc_result_h[pos] = ((u64)crc_readl(CRC_RESULT0_H + 8 * pos));

        crc_writel(BIT(pos), IRQ_CLR);
        int_status &= ~(1ULL << (pos));

        if ((pos + 1) == crc_hd_info.cmd_num)
            crc_hd_info.busy = 0;
    }
}

static int crc_compare_test(enum crc_algo algo, u64 init_value, u64 addr, u32 size)
{
    u64 hard_crc = 0, soft_crc = 0;

    hard_crc_calc(algo, init_value, addr, size, &hard_crc);
    soft_crc_calc(algo, init_value, addr, size, &soft_crc);
    if ((soft_crc & 0xFFFFFFFF) != (hard_crc & 0xFFFFFFFF)
        || (soft_crc >> 32) != (hard_crc >> 32)) {
        printf("%d crc algo compare error\n", algo);
        printf("soft crc: 0x%x, 0x%x\n", soft_crc >> 32, soft_crc & 0xFFFFFFFF);
        printf("hard crc: 0x%x, 0x%x\n", hard_crc >> 32, hard_crc & 0xFFFFFFFF);
        return -1;
    }
    return 0;
}

static int crc_base_test(void *data)
{
    int i, ret;

    crc_hd_info.cmd_num = 16;
    for (i = 0; i < CRC_ALGO_MAX; i++) {
        ret = crc_compare_test(i, 0xFFFFFFFFFFFFFFFF, (u64)(uintptr_t)data, CALC_SIZE);
        if (ret) {
            printf("crc %d algo test error\n", i);
            crc_hd_info.cmd_num = 1;
            return -1;
        } else {
            printf("crc %s test ok\n", crc_algo_name[i]);
        }
    }
    crc_hd_info.cmd_num = 1;

    return 0;
}

static int crc_init_val_test(void *data)
{
    int ret;

    ret = crc_compare_test(CRC32, 0x1234567887654321, (u64 )(uintptr_t)&data, CALC_SIZE);
    ret |= crc_compare_test(CRC64, 0x1234567887654321, (u64 )(uintptr_t)&data, CALC_SIZE);
    if (ret) {
        printf("crc init value test error\n");
        return -1;
    }

    return 0;
}

static int crc_max_size_test(void *data)
{
    u64 hard_crc;
    unsigned int start,end;

    memset((void *)0x40000000, 0, CRC_MAX_DATA_LEN);
    start = getCurrTime(MSEC);
    hard_crc_calc(CRC32, 0xFFFFFFFFFFFFFFFF, (u64 )0x110000000, CRC_MAX_DATA_LEN, &hard_crc);
    end = getCurrTime(MSEC);
    printf("speed: %d MB/s\n", CRC_MAX_DATA_LEN / (end - start) * 1000 / 1024 / 1024);
    if (0xf34b0952 != (hard_crc & 0xFFFFFFFF)) {
        printf("hard crc: 0x%x, 0x%x\n", hard_crc >> 32, hard_crc & 0xFFFFFFFF);
        return -1;
    }

    return 0;
}

static int crc_data_not_align_test(void *data)
{
    return crc_compare_test(CRC32, 0xFFFFFFFFFFFFFFFF, (u64 )0x200000, 64);
}

static int crc_error_inject_test(void *tmp)
{
    u64 hard_crc, soft_crc;
    u8 *data = (u8 *)tmp;

    hard_crc_calc(CRC16, Crc_16_CCITTStartValue, (u64)(uintptr_t)tmp, CALC_SIZE, &hard_crc);
    data[0] = ~data[0];
    soft_crc_calc(CRC16, Crc_16_CCITTStartValue, (u64)(uintptr_t)tmp, CALC_SIZE, &soft_crc);
    return (soft_crc & 0xFFFFFFFF) == (hard_crc & 0xFFFFFFFF)
        && (soft_crc >> 32) == (hard_crc >> 32);
}

struct test_case {
	const char *name;
	int (*fp)(void *data);
};

static struct test_case cases[] = {
	{"crc base test", crc_base_test},
	{"crc init value test", crc_init_val_test},
	{"crc max size test", crc_max_size_test},
	{"crc data not align test", crc_data_not_align_test},
	{"crc error inject test", crc_error_inject_test},
};

#define DDR_PADDR	0x110000000
#define DDR_ADDR	0x40000000
#define DDR_SIZE	0x40000000

int crc_test(void)
{
    u32 i;
    u8 data[256];
    int ret;

    data[0] = 0x0;
    data[1] = 0x0;
    data[2] = 0x0;
    data[3] = 0x0;
    data[4] = 0x12;
    data[5] = 0x34;
    data[6] = 0x56;
    data[7] = 0x78;

    ret = core0_config_remap0(REMAP_REGION_0, DDR_ADDR, DDR_SIZE, DDR_PADDR);
    if(ret) {
        printf("ddr remap error\n");
        return ret;
    }

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        ret = cases[i].fp(&data);
        printf("[ CASE ] %s is %s\n", cases[i].name, ret ? "Failed" : "Pass");
    }

    return 0;
}

void crc_init(int base, int axi_ostd)
{
    u32 data;
    u32 irq;
    crc_hd_info.base = base;
    crc_hd_info.axi_ostd = axi_ostd;
    crc_hd_info.cmd_num = 1;
    crc_hd_info.busy = 0;

    data = readl(CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB0);
    data |= BIT(30) | BIT(31);
    writel(data, CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB0);

    data = readl(CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST1);
    data &= ~(BIT(8) | BIT(9));
    writel(data, CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST1);

    data = readl(PERIPH_SYS_CLK_RST_BASE + PERIPH_SYS_CLK_RST_CLK_G_EB0);
    data |= BIT(31);
    writel(data, PERIPH_SYS_CLK_RST_BASE + PERIPH_SYS_CLK_RST_CLK_G_EB0);

    data = readl(PERIPH_SYS_CLK_RST_BASE + PERIPH_SYS_CLK_RST_CLK_G_EB1);
    data |= BIT(0);
    writel(data, PERIPH_SYS_CLK_RST_BASE + PERIPH_SYS_CLK_RST_CLK_G_EB1);

    data = readl(PERIPH_SYS_CLK_RST_BASE + PERIPH_SYS_CLK_RST_SW_RST_1);
    data |= (BIT(2) | BIT(3));
    writel(data, PERIPH_SYS_CLK_RST_BASE + PERIPH_SYS_CLK_RST_SW_RST_1);
    data &= ~(BIT(2) | BIT(3));
    writel(data, PERIPH_SYS_CLK_RST_BASE + PERIPH_SYS_CLK_RST_SW_RST_1);

    if (base == CRC_BASE)
        irq = SAFETY_CRC_IRQ;
    else
        irq = MAIN_CRC_IRQ;
    request_irq(irq, crc_irq_handler);
    enable_irq(irq);
#if (CDD_CRC_STL == STD_ON)
    Crc_StlInit(crc_hd_info.base);
#endif
}
