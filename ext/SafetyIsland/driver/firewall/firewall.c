/*
 * Copyright (c) 2013-2021, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "cmn.h"
#include "printf.h"

#define ENABLE 1
#define DISABLE 0

#define FIREWALL_REGION_NUM	8

#define REGION_SETTING_REG_SIZE	128	/* each set of region setting regs size */
#define MASTER_SETTING_REG_SIZE	4	/* each set of master setting regs size */

#define MASTER_ID_CA55                      0
#define MASTER_ID_SAFE_R5F0                 1
#define MASTER_ID_SAFE_R5F1                 2
#define MASTER_ID_SAFE_CE_CORE              3
#define MASTER_ID_SAFE_CE_KEY               4
#define MASTER_ID_SAFE_DMA_PER              5
#define MASTER_ID_SAFE_AXDMA                6
#define MASTER_ID_SAFE_CRC_ENGINE           7
#define MASTER_ID_SAFE_GZIPD                8
#define MASTER_ID_SAFE_RGMII                9
#define MASTER_ID_SAFE_SPI2AXI              10
#define MASTER_ID_SAFE_DAP                  11
#define MASTER_ID_NPU                       16
#define MASTER_ID_ISP                       17
#define MASTER_ID_MM                        18
#define MASTER_ID_VENC_DATAIN               19
#define MASTER_ID_VENC_MAIN                 30
#define MASTER_ID_JENC                      20
#define MASTER_ID_EMMC                      21
#define MASTER_ID_SDID                      22
#define MASTER_ID_FLASH_DMA_PER             23
#define MASTER_ID_USB                       24
#define MASTER_ID_CRC_ENGINE                25
#define MASTER_ID_PERIPH_DMA_PER            26
#define MASTER_ID_PERIPH_AXDMA              27
#define MASTER_ID_RGMII                     28

#define FIREWALL_BASE0      0x544000
#define FIREWALL_BASE1      0x548000
#define FIREWALL_BASE2      0x54C000
#define DDR_FIREWALL_BASE0  0xA014000
#define DDR_FIREWALL_BASE1  0xA018000

#define REGION_SETTING_REG(GRP_BASE)            ((GRP_BASE) + 0x0)
#define MASTER_SETTING_REG(GRP_BASE)            ((GRP_BASE) + 0x2000)
#define CFG_REG(GRP_BASE)                       ((GRP_BASE) + 0x2400)
#define PORT_ERROR_STATUS_INT_REG(GRP_BASE)     ((GRP_BASE) + 0x2800)

#define CHOSEN_MASTER_ID(GRP_BASE)              (MASTER_SETTING_REG(GRP_BASE) + 0x0)

#define REGION_START(GRP_BASE)                  (REGION_SETTING_REG(GRP_BASE) + 0x0)
#define REGION_END(GRP_BASE)                    (REGION_SETTING_REG(GRP_BASE) + 0x4)
#define REGION_EN(GRP_BASE)                     (REGION_SETTING_REG(GRP_BASE) + 0x8)
#define REGION_PERMITTED_MASTER0(GRP_BASE)      (REGION_SETTING_REG(GRP_BASE) + 0xC)
#define REGION_WRITE_CONTROL(GRP_BASE)          (REGION_SETTING_REG(GRP_BASE) + 0x24)
#define REGION_UPD_PRMTD_MASTER(GRP_BASE)       (REGION_SETTING_REG(GRP_BASE) + 0x54)
#define REGION_IGNORE_MASTER_PROT(GRP_BASE)     (REGION_SETTING_REG(GRP_BASE) + 0x3C)

#define AUTO_CLK_GATING(GRP_BASE)               (CFG_REG(GRP_BASE) + 0xC)

#define BIT_FIREWALL_AUTO_CLK_GATE_EN   (1 << 0)
#define BIT_FIREWALL_REGION_EN          (1 << 0)


#define SAFETY_CLK_RST_BASE             (0x600000)
#define SAFETY_CLK_G_EB0_SET            (SAFETY_CLK_RST_BASE + 0x440)
#define SAFETY_CLK_G_EB0_CLR            (SAFETY_CLK_RST_BASE + 0x840)
#define SAFETY_SW_RST1_CLR              (SAFETY_CLK_RST_BASE + 0x924)

#define DDR_CLK_RST_BASE                (0xa000000)
#define DDR_CLK_G_EB0_SET               (DDR_CLK_RST_BASE + 0x440)
#define DDR_CLK_G_EB0_CLR               (DDR_CLK_RST_BASE + 0x840)
#define DDR_SW_RST1_CLR                 (DDR_CLK_RST_BASE + 0x924)

#define FIREWALL_ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
#define uint32_t u32
#define uint8_t u8

#define MAX_FIREWALL_DEV_NUM 5

typedef struct {
	uint8_t mst_id;
	uint8_t mst_index;
} fw_master_param_t;

typedef struct {
	unsigned long grp_base;
	uint32_t id;
	uint32_t max_master_num;
	uint32_t master_num;
	const fw_master_param_t *master;
} fw_dev_t;

typedef struct {
	const fw_dev_t *fw_dev;
	uint32_t region_start_4KB;
	uint32_t region_end_4KB;
	uint32_t permitted_master;
	uint32_t writeable;
	uint32_t mst_ignore;
} fw_region_t;

static void firewall_reg_write(unsigned long addr, uint32_t value)
{
	writel(value, addr);
}

static void firewall_pclk_enable(int enable)
{
	if (enable) {
#ifdef FIREWALL_CV_TEST
		firewall_reg_write(SAFETY_CLK_G_EB0_SET, 0x38000000);
#endif
		firewall_reg_write(DDR_CLK_G_EB0_SET, 0x1800000);
	} else {
#ifdef FIREWALL_CV_TEST
		firewall_reg_write(SAFETY_CLK_G_EB0_CLR, 0x38000000);
#endif
		firewall_reg_write(DDR_CLK_G_EB0_CLR, 0x1800000);
	}
}

static void firewall_rst_deassert(void)
{
#ifdef FIREWALL_CV_TEST
	firewall_reg_write(SAFETY_SW_RST1_CLR, 0xe0);
#endif
	firewall_reg_write(DDR_SW_RST1_CLR, 0x6);
}

static void firewall_region_enable(uintptr_t grp_base, int region, int enable)
{
	if (enable)
		firewall_reg_write(REGION_EN(grp_base) + region * REGION_SETTING_REG_SIZE,
				BIT_FIREWALL_REGION_EN);
	else
		firewall_reg_write(REGION_EN(grp_base) + region * REGION_SETTING_REG_SIZE, 0);
}

static const fw_master_param_t fw_mst_ddr_p01[] = {
	{MASTER_ID_CA55 , 0},
	{MASTER_ID_SAFE_R5F0, 1},
	{MASTER_ID_SAFE_R5F1, 2},
	{MASTER_ID_SAFE_CE_CORE ,3},
	{MASTER_ID_SAFE_DMA_PER ,4},
	{MASTER_ID_SAFE_AXDMA, 5},
	{MASTER_ID_SAFE_CRC_ENGINE, 6},
	{MASTER_ID_SAFE_GZIPD, 7},
	{MASTER_ID_SAFE_RGMII, 8},
	{MASTER_ID_SAFE_SPI2AXI, 9},
	{MASTER_ID_SAFE_DAP, 10},
	{MASTER_ID_NPU, 11},
};

static const fw_master_param_t fw_mst_ddr_p24[] = {
	{MASTER_ID_ISP, 0},
	{MASTER_ID_MM, 1},
	{MASTER_ID_VENC_DATAIN, 2},
	{MASTER_ID_VENC_MAIN, 3},
	{MASTER_ID_JENC, 4},
	{MASTER_ID_EMMC , 5},
	{MASTER_ID_SDID, 6},
	{MASTER_ID_FLASH_DMA_PER, 7},
	{MASTER_ID_USB, 8},
	{MASTER_ID_CRC_ENGINE, 9},
	{MASTER_ID_PERIPH_DMA_PER, 10},
	{MASTER_ID_PERIPH_AXDMA, 11},
	{MASTER_ID_RGMII, 12},
};

#ifdef FIREWALL_CV_TEST
static const fw_master_param_t fw_mst_safe2main[] = {
	{MASTER_ID_SAFE_R5F0, 0},
	{MASTER_ID_SAFE_R5F1, 1},
	{MASTER_ID_SAFE_CE_CORE ,2},
	{MASTER_ID_SAFE_DMA_PER ,3},
	{MASTER_ID_SAFE_AXDMA, 4},
	{MASTER_ID_SAFE_CRC_ENGINE, 5},
	{MASTER_ID_SAFE_GZIPD, 6},
	{MASTER_ID_SAFE_SPI2AXI, 7},
};

static const fw_master_param_t fw_mst_main2safe[] = {
	{MASTER_ID_CA55 , 0},
	{MASTER_ID_PERIPH_DMA_PER, 1},
	{MASTER_ID_PERIPH_AXDMA, 2},
	{MASTER_ID_RGMII, 3},
};

static const fw_master_param_t fw_mst_ocm[] = {
	{MASTER_ID_SAFE_R5F0, 0},
	{MASTER_ID_SAFE_R5F1, 1},
	{MASTER_ID_SAFE_CE_CORE ,2},
	{MASTER_ID_SAFE_DMA_PER ,3},
	{MASTER_ID_SAFE_AXDMA, 4},
	{MASTER_ID_SAFE_CRC_ENGINE, 5},
	{MASTER_ID_SAFE_GZIPD, 6},
	{MASTER_ID_SAFE_RGMII, 7},
	{MASTER_ID_SAFE_SPI2AXI, 8},
	{MASTER_ID_SAFE_DAP, 9},
	{MASTER_ID_CA55 , 10},
	{MASTER_ID_PERIPH_DMA_PER, 11},
	{MASTER_ID_PERIPH_AXDMA, 12},
	{MASTER_ID_RGMII, 13},
};
#endif

static const fw_dev_t fw_device[] = {
#ifdef FIREWALL_CV_TEST
	{
		.grp_base = FIREWALL_BASE0, // Main Bus to Safety Bus 4
		.id = 0,
		.max_master_num = 4,
		.master_num = FIREWALL_ARRAY_SIZE(fw_mst_main2safe),
		.master = fw_mst_main2safe,
	},
	{
		.grp_base = FIREWALL_BASE1, // 2M OCM 16
		.id = 1,
		.max_master_num = 16,
		.master_num = FIREWALL_ARRAY_SIZE(fw_mst_ocm),
		.master = fw_mst_ocm,
	},
	{
		.grp_base = FIREWALL_BASE2, // Satety Bus to Main Bus 8
		.id = 2,
		.max_master_num = 8,
		.master_num = FIREWALL_ARRAY_SIZE(fw_mst_safe2main),
		.master = fw_mst_safe2main,
	},
#endif
	{
		.grp_base = DDR_FIREWALL_BASE0, // ddr port0-1,for CPU, SAFETY, NPU
		.id = 3,
		.max_master_num = 13,
		.master_num = FIREWALL_ARRAY_SIZE(fw_mst_ddr_p01),
		.master = fw_mst_ddr_p01,
	},
	{
		.grp_base = DDR_FIREWALL_BASE1, // ddr port2-4,for others
		.id = 4,
		.max_master_num = 13,
		.master_num = FIREWALL_ARRAY_SIZE(fw_mst_ddr_p24),
		.master = fw_mst_ddr_p24,
	},
};

static const fw_region_t fw_region[] = {
#ifdef FIREWALL_CV_TEST
	{
		.fw_dev = &fw_device[3], // ddr port0-1,for CPU, SAFETY, NPU
		.region_start_4KB = 0x200000000 >> 12,
		.region_end_4KB = 0x2fffff000 >> 12,
		.permitted_master = 0x1f,
		.writeable = 0xfff,
		.mst_ignore = 0xfff,
	},
	{
		.fw_dev = &fw_device[3], // ddr port0-1,for CPU, SAFETY, NPU
		.region_start_4KB = 0x200001000 >> 12,
		.region_end_4KB = 0x200001000 >> 12,
		.permitted_master = 0xfff,
		.writeable = 0xfff,
		.mst_ignore = 0xfff,
	},
	{
		.fw_dev = &fw_device[4], // ddr port2-4,for others
		.region_start_4KB = 0x200000000 >> 12,
		.region_end_4KB = 0x200000000 >> 12,
		.permitted_master = 0xfff,
		.writeable = 0xfff,
		.mst_ignore = 0xfff,
	},
	{
		.fw_dev = &fw_device[1], // 2M OCM
		.region_start_4KB = 0x300000 >> 12,
		.region_end_4KB = 0x300000 >> 12,
		.permitted_master = 0xffff,
		.writeable = 0xffff,
		.mst_ignore = 0xffff,
	},
	{
		.fw_dev = &fw_device[2], // Satety Bus to Main Bus
		.region_start_4KB = 0x200000000 >> 12,
		.region_end_4KB = 0x2fffff000 >> 12,
		.permitted_master = 0xff,
		.writeable = 0xff,
		.mst_ignore = 0xff,
	},
	{
		.fw_dev = &fw_device[0], // Main Bus to Safety Bus
		.region_start_4KB = 0x200000 >> 12,
		.region_end_4KB = 0x3ff000 >> 12,
		.permitted_master = 0xf,
		.writeable = 0xf,
		.mst_ignore = 0xf,
	},
#endif
};

static void firewall_init_regions(void)
{
	int i = 0;
	int region_id[MAX_FIREWALL_DEV_NUM] = {0};
	int dev_id = 0;

	for(i = 0; i < FIREWALL_ARRAY_SIZE(fw_region);i++) {
		dev_id = fw_region[i].fw_dev->id;
		/* set region start and end */
		firewall_reg_write(REGION_START(fw_region[i].fw_dev->grp_base) + region_id[dev_id] * REGION_SETTING_REG_SIZE,
						fw_region[i].region_start_4KB);
		firewall_reg_write(REGION_END(fw_region[i].fw_dev->grp_base) + region_id[dev_id] * REGION_SETTING_REG_SIZE,
						fw_region[i].region_end_4KB);

		/* region permitted master */
		firewall_reg_write(REGION_PERMITTED_MASTER0(fw_region[i].fw_dev->grp_base) + region_id[dev_id] * REGION_SETTING_REG_SIZE,
						fw_region[i].permitted_master);

		/* region writeable master */
		firewall_reg_write(REGION_WRITE_CONTROL(fw_region[i].fw_dev->grp_base) + region_id[dev_id] * REGION_SETTING_REG_SIZE,
						fw_region[i].writeable);

		/* region ignore master */
		firewall_reg_write(REGION_IGNORE_MASTER_PROT(fw_region[i].fw_dev->grp_base) + region_id[dev_id] * REGION_SETTING_REG_SIZE,
						fw_region[i].mst_ignore);

		/* update */
		firewall_reg_write(REGION_UPD_PRMTD_MASTER(fw_region[i].fw_dev->grp_base) + region_id[dev_id] * REGION_SETTING_REG_SIZE, 1);

		/* region en */
		firewall_region_enable(fw_region[i].fw_dev->grp_base, region_id[dev_id], ENABLE);
		region_id[dev_id]++;
	}
}


static void firewall_init_masters(void)
{
	int i = 0, j = 0;

	for(i = 0; i < FIREWALL_ARRAY_SIZE(fw_device); i++) {
		for (j = 0; j < fw_device[i].master_num; j++) {
			if (fw_device[i].master[j].mst_index >= fw_device[i].max_master_num) {
				continue;
			}
			firewall_reg_write(CHOSEN_MASTER_ID(fw_device[i].grp_base) + fw_device[i].master[j].mst_index * MASTER_SETTING_REG_SIZE,
							fw_device[i].master[j].mst_id);
		}
	}
}

static void firewall_auto_clk_gateing(int enable)
{
	int i;
	if (enable) {
		for(i = 0; i < FIREWALL_ARRAY_SIZE(fw_device); i++) {
			firewall_reg_write(AUTO_CLK_GATING(fw_device[i].grp_base),
							BIT_FIREWALL_AUTO_CLK_GATE_EN);
		}
	} else {
		for(i = 0; i < FIREWALL_ARRAY_SIZE(fw_device); i++) {
			firewall_reg_write(AUTO_CLK_GATING(fw_device[i].grp_base), 0);
		}
	}
}

void firewall_config(void)
{
	firewall_pclk_enable(ENABLE);

	firewall_rst_deassert();

	firewall_init_masters();

	//region config
	firewall_init_regions();

	firewall_auto_clk_gateing(DISABLE);
}
