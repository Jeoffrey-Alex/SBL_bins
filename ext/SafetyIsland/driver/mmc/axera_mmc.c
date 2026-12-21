#include "sdhci_cdns.h"
#include "printf.h"
#include "mmc.h"
#include "ff.h"
#include "boot.h"
#include "timer.h"
#include "chip_reg.h"

// #define SD_PWR_EN_GPIO_OFFSET  0x18    //GPIO5_A05

// void sd_set_power(void)
// {
// 	/* sd_power_en pin defconfig func 6:GPIO5_A05, set output high*/
// 	writel(0x3, (GPIO5_BASE + SD_PWR_EN_GPIO_OFFSET));
// }

void sd_pins_config(void)
{
	//sd_pwr_en GPIO5_A05 gpio function is default, sd power supply
	//sd_set_power();//By default, the hardware supplies power to the sd card, the rom does not need to be concerned, and the default is the gpio input state.
	//select sd_pwr_sw function, sd_pwr_sw GPIO5_A06 gpio function is default, needn't configure

	//select sd_det_n function, sd_det_n GPIO4_A17 gpio function is default, needn't configure

	// SD I/O pin config: pull up
	writel(BIT(7), PIN_MUX_G8_SD_DAT0_SET);
	writel(BIT(7), PIN_MUX_G8_SD_DAT1_SET);
	writel(BIT(7), PIN_MUX_G8_SD_DAT2_SET);
	writel(BIT(7), PIN_MUX_G8_SD_DAT3_SET);
	writel(BIT(7), PIN_MUX_G8_SD_CMD_SET);
}

#define EMMC_RSTN_GPIO_OFFSET    0x48    //GPIO6_A17
#define EMMC_PWR_EN_GPIO_OFFSET  0x14    //GPIO5_A04

void emmc_set_power(void)
{
	/* emmc_power_en pin defconfig func 6:GPIO5_A04, set output high*/
	writel(0x3, (GPIO5_BASE + EMMC_PWR_EN_GPIO_OFFSET));
}

void emmc_pins_config(void)
{
	/* eMMC card power supply */
	emmc_set_power();
	/* emmc cmd/data pad set to pu , ds pin defconfig set to pd,  enable schmit, clk pin defconfig disable pu/pd */
	writel(BIT(7), PIN_MUX_G9_EMMC_DAT7_SET);
	writel(BIT(7), PIN_MUX_G9_EMMC_DAT6_SET);
	writel(BIT(7), PIN_MUX_G9_EMMC_DAT5_SET);
	writel(BIT(7), PIN_MUX_G9_EMMC_DAT4_SET);
	writel(BIT(7), PIN_MUX_G9_EMMC_DAT3_SET);
	writel(BIT(7), PIN_MUX_G9_EMMC_DAT2_SET);
	writel(BIT(7), PIN_MUX_G9_EMMC_DAT1_SET);
	writel(BIT(7), PIN_MUX_G9_EMMC_DAT0_SET);
	writel(BIT(7), PIN_MUX_G9_EMMC_CMD_SET);
	writel(BIT(6), PIN_MUX_G9_EMMC_DS_SET);

	/* emmc_reset_n pin need switch to GPIO6_A17, pu, then can output 0 or 1 */
	writel(0x60083, PIN_MUX_G9_EMMC_RESET_N_SET);

	//default output high
	writel(0x3, (GPIO6_BASE + EMMC_RSTN_GPIO_OFFSET));
}

void emmc_reset(void)
{
	//JEDEC Standard No. 84-B51, RST_n to Command time min 200us, tRSTW RST_n pulse width min 1us.
	writel(0x2, (GPIO6_BASE + EMMC_RSTN_GPIO_OFFSET));
	udelay(10);
	writel(0x3, (GPIO6_BASE + EMMC_RSTN_GPIO_OFFSET));
	udelay(200);//200us delete
}

