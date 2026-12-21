#include "mmc.h"
#include "errno.h"
#include "cmn.h"
//#include "secure.h"        //mark done: comment this line to ensure compilation
#include "sdhci_cdns.h"
#include "timer.h"
#include "chip_reg.h"
//#include "config.h"        //mark done: comment this line to ensure compilation
#include "boot.h"
#include "board.h"
#include "trace.h"
#include "printf.h"

#define EMMC_S0_SDCD_N(x)	((x & 0x1) << 26)//[26]	Card Detection
#define EMMC_S0_SDWP_N(x)	((x & 0x1) << 25)//[25]	Write Protect, default is 1 disable
#define EMMC_S0_CLE(x)	        ((x & 0x1) << 24)//[24]	Current Limit Error
#define EMMC_ICS(x)	        ((x & 0x1) << 23)//[23]	Internal Clock Stable
#define EMMC_ICE	        BIT(22)//[22]	RO, Internal Clock Enable
#define EMMC_M_DESC	        BIT(21)//[21]	RO, Descriptor transfer flag, 1 when transmitted using SDMA or SDMA2.
#define EMMC_BOOT_EN(x)	        ((x & 0x1) << 20)//[20]	1-The boot operation starts automatically start after the hardware reset ended. 0-The host does not start boot operation.
#define EMMC_BOOT_ACK_EN(x)	((x & 0x1) << 19)//[19] 1-expects to receive Boot Acknowledge Pattern; 0- The host does not expect Boot Acknowledge Pattern.
#define EMMC_BOOT_METHOD(x)	((x & 0x1) << 18)//[18]	0 - CMD line changes to low triggers boot operation, 1 - CMD0 with argument 0xFFFFFFFA triggers boot operation.
#define EMMC_BOOT_BUSWIDTH(x)	((x & 0x3) << 16)//[17:16] 0 - 1-bit mode, 1 - 4-bit mode, 2 - 8-bit mode, 3 - reserved.
#define EMMC_BOOT_SDCLKDIV(x)   ((x & 0x3FF) << 6) //[15:6] The clock frequency can be calculated in similarly to the SDCLK Frequency Select registers.
#define EMMC_BOOT_ADDRWIDTH(x)	((x & 0x1) << 5) // [5] System address bus width (0 - 32 bits,1 - 64 bits).
#define EMMC_BOOT_BVS(x)	((x & 0x7) << 2) //BIT[4:2] The value overwrites the SRS10.BVS (SD Bus Voltage Select);101b - 1.8V (typical) for embedded; 110b - 3.0V (typical); 111b - 3.3V (typical).
#define EMMC_BOOT_SPEEDMODE(x)	((x & 0x3) << 0) //BIT[1:0] 0-eMMC Legacy (backward compatible mode), 1-EMMC SDR, 2-EMMC DDR.

/* This port is set high when the Boot Acknowledge Status is received during boot operation. This port should be ignored when boot_ack_en is low. */
#define EMMC_BOOT_ACK	         BIT(22) //	RO	1'h0
/* This port is set high when operation is successfully completed. This port should be ignored when boot_err is set high. */
#define EMMC_BOOT_DONE	         BIT(21) //	RO	1'h0
/* This port is high when error was detected during boot operation. The error type can be read from HRS registers(HRS36 - eMMC Boot Status Register and HRS03 - AXI ERROR Responses Register ) */
#define EMMC_BOOT_ERR	         BIT(20) //	RO	1'h0
#define EMMC_BOOT_TIMEOUT_ACK(x) ((x & 0xF) << 16) //	[19:16]	RW	4'h0
#define EMMC_BOOT_TIMEOUT_DAT(x) ((x & 0xF) << 12) //  [15:12]	RW	4'h0
/*The delay value that will be written to PHY register before starting boot operation. Refer to SD/eMMC PHY documentation for more details on delay values.*/
#define EMMC_BOOT_PHYIDLY(x)     ((x & 0xFF) << 4) //	[11:4]	RW	8'h0
#define EMMC_BOOT_SDCDIS(x)      ((x & 0xF) << 0) //	[3:0]	RW	4'h0

static int boot_mode_setting(u32 flash_type, u32 read_addr, u32 clk, u32 blockcnt)
{
	int div = 0;
	u32 dly = 0;
	u32 clk_cmd_dly = 0;
	if ((flash_type != FLASH_EMMC_BOOT) && (flash_type != FLASH_EMMC_DUAL_BOOT))
		return -1;

	switch(clk) {
		case HS_EMMC_CLK:
			div = 0x2; //200M/4=50M
			dly = 2;
			clk_cmd_dly = 600; //300M 2us
			break;
		case LEGACY_EMMC_CLK:
			div = 0x4; //200M/8=25M
			dly = 0;
			clk_cmd_dly = 1200; //300M 4us
			break;
		case DEFAULT_EMMC_CLK:
			div = 0xA; //200M/20=10M
			dly = 18;
			clk_cmd_dly = 3000; //300M 10us
			break;
		default:
			break;
	}
	// clr set bit
	writel(EMMC_ICS(0x1) | EMMC_BOOT_ADDRWIDTH(0x1) | EMMC_BOOT_BUSWIDTH(0x3) | EMMC_BOOT_SDCLKDIV(0x3FF) | EMMC_BOOT_METHOD(0x1) | EMMC_BOOT_BVS(0x7)\
			| EMMC_BOOT_ACK_EN(0x1) | EMMC_BOOT_EN(0x1) | EMMC_BOOT_SPEEDMODE(0x3), FLASH_SYS_GLB_EMMC0_CLR);

	/* 64bit addr, sdr(hs mode), 4bit, 50M/25M/10M, cmd0(0xFFFFFFFA), EMMC_BOOT_BVS(0x5) can not setting, default set 1.8V */
	/* EMMC_BOOT_BVS(0x5) set invalid, I/O voltage is controlled by external pin ctrl. */
	if (get_emmc_voltage()) { //1.8V
		writel(EMMC_ICS(0x1) | EMMC_BOOT_ADDRWIDTH(0x1) | EMMC_BOOT_BUSWIDTH(0x1) | EMMC_BOOT_SDCLKDIV(div) | EMMC_BOOT_METHOD(0x1) | EMMC_BOOT_BVS(0x5)\
					| EMMC_BOOT_ACK_EN(0x1) | EMMC_BOOT_EN(0x1) | EMMC_BOOT_SPEEDMODE(0x1), FLASH_SYS_GLB_EMMC0_SET);
	} else { //3.3V
		writel(EMMC_ICS(0x1) | EMMC_BOOT_ADDRWIDTH(0x1) | EMMC_BOOT_BUSWIDTH(0x1) | EMMC_BOOT_SDCLKDIV(div) | EMMC_BOOT_METHOD(0x1) | EMMC_BOOT_BVS(0x7)\
					| EMMC_BOOT_ACK_EN(0x1) | EMMC_BOOT_EN(0x1) | EMMC_BOOT_SPEEDMODE(0x1), FLASH_SYS_GLB_EMMC0_SET);
	}

	/* set read addr */
	writel(0, FLASH_SYS_GLB_EMMC1_SET); //high_addr = 0
	writel(read_addr, FLASH_SYS_GLB_EMMC2_SET); //low_addr

	/* set block cnt, How many block to read? */
	writel(0xFFFF, FLASH_SYS_GLB_EMMC3_CLR); //CLR
	writel(blockcnt, FLASH_SYS_GLB_EMMC3_SET);

	/* set blocksize to 512B */
	writel(0x200, FLASH_SYS_GLB_EMMC4_SET);

	/* set power clk dly,It defines delay between enabling power supply and enabling SDCLK. The delay is defined in number of CLK clock cycles, min 1ms. */
	writel(300000, FLASH_SYS_GLB_EMMC5_SET);

	/* set clk cmd dly,It defined delay between enabling SDCLK and issuing the boot trigger. The delay is defined in number of CLK clock cycles. */
	writel(clk_cmd_dly, FLASH_SYS_GLB_EMMC6_SET);

	/* Boot Data Transfer Timeout, It defines timeout value for the triggerfirst block period and block gap period.The delay is defined identically as the SRS11.DTCV. */
	writel(EMMC_BOOT_TIMEOUT_DAT(0xE), FLASH_SYS_GLB_EMMC7_SET);//0xE = t_sdmclk*2^(27+2)
	writel(EMMC_BOOT_TIMEOUT_ACK(0xE), FLASH_SYS_GLB_EMMC7_SET);
	/* set phy input delayline */
	writel(EMMC_BOOT_PHYIDLY(dly), FLASH_SYS_GLB_EMMC7_SET);

	return 0;
}

static void set_sw_reset(void)
{
	writel(BIT(6) | BIT(5), FLASH_SYS_CK_RST_G_EB_CLR);
	writel(BIT(7) | BIT(6), FLASH_SYS_CK_RST_SW_RST0_SET);
	writel(BIT(7) | BIT(6), FLASH_SYS_CK_RST_SW_RST0_CLR);
	writel(BIT(6) | BIT(5), FLASH_SYS_CK_RST_G_EB_SET);
}

int wait_transfer_complete(void)
{
	int timeout = 10000; //1s
	int boot_status;
	int boot_done;

	do {
		boot_status = readl(EMMC_BASE + SDHCI_BOOT_STATUS);
		boot_done = readl(FLASH_SYS_GLB_EMMC7);

		if (((boot_done & EMMC_BOOT_DONE) >> 21 == 1) && (boot_status == 0))
			break;
		if (timeout <= 0) {
			info("\r\ntimeout , boot_done = 0x%x\r\n", boot_done);
			return -ETRANS_TIMEOUT;
		}
		udelay(100);
		timeout--;

	} while(1);

	return 0;
}
#if 0
int emmc_go_preidle(void *host)
{
	int ret;
	struct mmc_cmd cmd;
	cmd.cmdarg = 0xf0f0f0f0;
	cmd.cmdidx = MMC_CMD_GO_IDLE_STATE;
	cmd.resp_type = MMC_RSP_NONE;
	ret = sdhci_send_cmd(host, &cmd, NULL);
	if (ret)
		return ret;
	return 0;
}
#endif

int emmc_boot_init(u32 flash_type, u32 clk, u32 bus_width, u32 read_cnt)
{
	int ret = 0;
	/* set clk source to 200M is default, needn't configure*/
	trace(EMMC_ALT_BOOT, EMMC_ALT_BOOT_START);
	/* pins config */
	emmc_pins_config();
	/* bus and IP reset */
	set_sw_reset();
	/* eMMC H/W reset */
	emmc_reset();
	trace(EMMC_ALT_BOOT, EMMC_ALT_BOOT_CARD_RESET);
	/* haps test start, because h/w reset is invalid. */
	// sdhci_host_init(sdhci_host, CARD_EMMC);
	// sdhci_host_start(sdhci_host, CARD_EMMC);
	// sdhci_set_clock(sdhci_host, 4000000, CLK_200M);
	// emmc_go_preidle(sdhci_host);
	// udelay(1000);
	/* haps test end*/

	/* eMMC alternative boot mode config */
	ret = boot_mode_setting(flash_type, EMMC_BOOT_BASE, clk, read_cnt);//0x200 blk cnt = 256K
	if (ret < 0)
		return ret;
	trace(EMMC_ALT_BOOT, EMMC_ALT_BOOT_CONFIG_COMPLETE);
	/* trigger boot */
	set_sw_reset();
	trace(EMMC_ALT_BOOT, EMMC_ALT_BOOT_AFTER_TRIGGER_BOOT);
	/* waiting for data complete */
	ret = wait_transfer_complete();
	if (ret < 0) {
		trace(EMMC_ALT_BOOT, EMMC_ALT_BOOT_TIMEOUT_FAILED);
		info("boot mode transfer fail\n");
		ret = -1;
	}
	trace(EMMC_ALT_BOOT, EMMC_ALT_BOOT_FINISH);
	// info("\r\nemmc_boot_init ret : %d\r\n", ret);
	return ret;
}
