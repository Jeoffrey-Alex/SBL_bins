
/*
* @file           Pwm.c
*/

#include "Pwm.h"
#include "m57_chip_reg.h"
#include "sample_pwm.h"
/*=================================================================================================
*                          LOCAL TYPEDEFS (STRUCTURES, UNIONS, ENUMS)
=================================================================================================*/

/*=================================================================================================
*                                       LOCAL MACROS
=================================================================================================*/

/*=================================================================================================
*                                      GLOBAL CONSTANTS
=================================================================================================*/

/**
* @brief          PWM base address array
* @details        PWM base address array
*
*/
#define AXERA_PWM_0_BASEADDR                 ((uint32)0x11005000UL)      /*isp domain*/
#define AXERA_PWM_1_BASEADDR                 ((uint32)0x00539000UL)     //safety domain
#define AXERA_PWM_2_BASEADDR                 ((uint32)0x00559000UL)     //safety domain


const uint32 PWM_u32BaseAddress[3] = {
        AXERA_PWM_0_BASEADDR, /*isp domain*/
		AXERA_PWM_1_BASEADDR,
		AXERA_PWM_2_BASEADDR,
};

/*=================================================================================================
*                                       LOCAL CONSTANTS
=================================================================================================*/

/*=================================================================================================
*                                       GLOBAL VARIABLES
=================================================================================================*/
#define PWM_FTM_MODULE_CHANNELS_NO      (16U)
static Pwm_PeriodType Pwm_Ftm_Period_ClkCnt[PWM_FTM_MODULE_CHANNELS_NO];

/*=========================================================================================*/
/*                              REGISTER BIT DEFINITION                                    */

#define WRAP_CK_RST_CLK_G_EB_0_ADDR32()                 (CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB0)
#define WRAP_CK_RST_SW_RST_0_ADDR32()                   (CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST0)
#define WRAP_CK_RST_SW_RST_1_ADDR32()                   (CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST1)

#define SEN_CK_RST_CFG_CLK_G_EB_0_SET_ADDR32()           (SEN_CK_RST_CFG_CLK_G_EB_0_SET)
#define SEN_CK_RST_CFG_CLK_G_EB_0_CLR_ADDR32()           (SEN_CK_RST_CFG_CLK_G_EB_0_CLR)

#define SEN_CK_RST_CFG_SW_RST_0_SET_ADDR32()             (SEN_CK_RST_CFG_SW_RST_0_SET)
#define SEN_CK_RST_CFG_SW_RST_0_CLR_ADDR32()             (SEN_CK_RST_CFG_SW_RST_0_CLR)
/**
* @brief sw_rst_0 registers bit mask.
*/
#define SW_RST_0_SAFE_AXERA_PWM1_SW_PRST_MASK_U32       ((uint32)0x00008000UL)
#define SW_RST_0_SAFE_AXERA_PWM11_SW_RST_MASK_U32       ((uint32)0x00010000UL)
#define SW_RST_0_SAFE_AXERA_PWM12_SW_RST_MASK_U32       ((uint32)0x00020000UL)
#define SW_RST_0_SAFE_AXERA_PWM13_SW_RST_MASK_U32       ((uint32)0x00040000UL)
#define SW_RST_0_SAFE_AXERA_PWM14_SW_RST_MASK_U32       ((uint32)0x00080000UL)
#define SW_RST_0_SAFE_AXERA_PWM15_SW_RST_MASK_U32       ((uint32)0x00100000UL)
#define SW_RST_0_SAFE_AXERA_PWM16_SW_RST_MASK_U32       ((uint32)0x00200000UL)
#define SW_RST_0_SAFE_AXERA_PWM17_SW_RST_MASK_U32       ((uint32)0x00400000UL)
#define SW_RST_0_SAFE_AXERA_PWM18_SW_RST_MASK_U32       ((uint32)0x00800000UL)
#define SW_RST_0_SAFE_AXERA_PWM2_SW_PRST_MASK_U32       ((uint32)0x01000000UL)
#define SW_RST_0_SAFE_AXERA_PWM21_SW_RST_MASK_U32       ((uint32)0x02000000UL)
#define SW_RST_0_SAFE_AXERA_PWM22_SW_RST_MASK_U32       ((uint32)0x04000000UL)
#define SW_RST_0_SAFE_AXERA_PWM23_SW_RST_MASK_U32       ((uint32)0x08000000UL)
#define SW_RST_0_SAFE_AXERA_PWM24_SW_RST_MASK_U32       ((uint32)0x10000000UL)
#define SW_RST_0_SAFE_AXERA_PWM25_SW_RST_MASK_U32       ((uint32)0x20000000UL)
#define SW_RST_0_SAFE_AXERA_PWM26_SW_RST_MASK_U32       ((uint32)0x40000000UL)
#define SW_RST_0_SAFE_AXERA_PWM27_SW_RST_MASK_U32       ((uint32)0x80000000UL)
/**
* @brief sw_rst_1 registers bit mask.
*/
#define SW_RST_1_SAFE_AXERA_PWM28_SW_RST_MASK_U32       ((uint32)0x00000001UL)

/**
* @brief clk_g_eb_0 registers bit mask.
*/
#define CLK_G_EB_0_PCLK_SAFE_AXERA_PWM1_EB_MASK_U32      ((uint32)0x00000020UL)
#define CLK_G_EB_0_CLK_SAFE_AXERA_PWM11_EB_MASK_U32      ((uint32)0x00000040UL)
#define CLK_G_EB_0_CLK_SAFE_AXERA_PWM12_EB_MASK_U32      ((uint32)0x00000080UL)
#define CLK_G_EB_0_CLK_SAFE_AXERA_PWM13_EB_MASK_U32      ((uint32)0x00000100UL)
#define CLK_G_EB_0_CLK_SAFE_AXERA_PWM14_EB_MASK_U32      ((uint32)0x00000200UL)
#define CLK_G_EB_0_CLK_SAFE_AXERA_PWM15_EB_MASK_U32      ((uint32)0x00000400UL)
#define CLK_G_EB_0_CLK_SAFE_AXERA_PWM16_EB_MASK_U32      ((uint32)0x00000800UL)
#define CLK_G_EB_0_CLK_SAFE_AXERA_PWM17_EB_MASK_U32      ((uint32)0x00001000UL)
#define CLK_G_EB_0_CLK_SAFE_AXERA_PWM18_EB_MASK_U32      ((uint32)0x00002000UL)

#define CLK_G_EB_0_PCLK_SAFE_AXERA_PWM2_EB_MASK_U32      ((uint32)0x00004000UL)
#define CLK_G_EB_0_CLK_SAFE_AXERA_PWM21_EB_MASK_U32      ((uint32)0x00008000UL)
#define CLK_G_EB_0_CLK_SAFE_AXERA_PWM22_EB_MASK_U32      ((uint32)0x00010000UL)
#define CLK_G_EB_0_CLK_SAFE_AXERA_PWM23_EB_MASK_U32      ((uint32)0x00020000UL)
#define CLK_G_EB_0_CLK_SAFE_AXERA_PWM24_EB_MASK_U32      ((uint32)0x00040000UL)
#define CLK_G_EB_0_CLK_SAFE_AXERA_PWM25_EB_MASK_U32      ((uint32)0x00080000UL)
#define CLK_G_EB_0_CLK_SAFE_AXERA_PWM26_EB_MASK_U32      ((uint32)0x00100000UL)
#define CLK_G_EB_0_CLK_SAFE_AXERA_PWM27_EB_MASK_U32      ((uint32)0x00200000UL)
#define CLK_G_EB_0_CLK_SAFE_AXERA_PWM28_EB_MASK_U32      ((uint32)0x00400000UL)

/*clk_g_eb_0_set 0ffset 0x440*/
#define CLK_G_EB_0_SEN_AXERA_PWM08_EB_SET_MASK_U32      ((uint32)0x00800000UL)
#define CLK_G_EB_0_SEN_AXERA_PWM07_EB_SET_MASK_U32      ((uint32)0x00400000UL)
#define CLK_G_EB_0_SEN_AXERA_PWM06_EB_SET_MASK_U32      ((uint32)0x00200000UL)
#define CLK_G_EB_0_SEN_AXERA_PWM05_EB_SET_MASK_U32      ((uint32)0x00100000UL)
#define CLK_G_EB_0_SEN_AXERA_PWM04_EB_SET_MASK_U32      ((uint32)0x00080000UL)
#define CLK_G_EB_0_SEN_AXERA_PWM03_EB_SET_MASK_U32      ((uint32)0x00040000UL)
#define CLK_G_EB_0_SEN_AXERA_PWM02_EB_SET_MASK_U32      ((uint32)0x00020000UL)
#define CLK_G_EB_0_SEN_AXERA_PWM01_EB_SET_MASK_U32      ((uint32)0x00010000UL)
#define CLK_G_EB_0_SEN_AXERA_PWM0_EB_SET_MASK_U32       ((uint32)0x00008000UL)

/*sw_rst_0_set offset 0x520*/
#define SW_RST_0_SEN_AXERA_PWM08_RST_SET_MASK_U32           ((uint32)0x00800000UL)
#define SW_RST_0_SEN_AXERA_PWM07_RST_SET_MASK_U32           ((uint32)0x00400000UL)
#define SW_RST_0_SEN_AXERA_PWM06_RST_SET_MASK_U32           ((uint32)0x00200000UL)
#define SW_RST_0_SEN_AXERA_PWM05_RST_SET_MASK_U32           ((uint32)0x00100000UL)
#define SW_RST_0_SEN_AXERA_PWM04_RST_SET_MASK_U32           ((uint32)0x00080000UL)
#define SW_RST_0_SEN_AXERA_PWM03_RST_SET_MASK_U32           ((uint32)0x00040000UL)
#define SW_RST_0_SEN_AXERA_PWM02_RST_SET_MASK_U32           ((uint32)0x00020000UL)
#define SW_RST_0_SEN_AXERA_PWM01_RST_SET_MASK_U32           ((uint32)0x00010000UL)
#define SW_RST_0_SEN_AXERA_PWM0_PRST_SET_MASK_U32           ((uint32)0x00008000UL)

/*clk_g_eb_0_clr 0x840*/
#define CLK_G_EB_0_CLR_SEN_AXERA_PWM08_CLR_MASK_U32      ((uint32)0x00800000UL)
#define CLK_G_EB_0_CLR_SEN_AXERA_PWM07_CLR_MASK_U32      ((uint32)0x00400000UL)
#define CLK_G_EB_0_CLR_SEN_AXERA_PWM06_CLR_MASK_U32      ((uint32)0x00200000UL)
#define CLK_G_EB_0_CLR_SEN_AXERA_PWM05_CLR_MASK_U32      ((uint32)0x00100000UL)
#define CLK_G_EB_0_CLR_SEN_AXERA_PWM04_CLR_MASK_U32      ((uint32)0x00080000UL)
#define CLK_G_EB_0_CLR_SEN_AXERA_PWM03_CLR_MASK_U32      ((uint32)0x00040000UL)
#define CLK_G_EB_0_CLR_SEN_AXERA_PWM02_CLR_MASK_U32      ((uint32)0x00020000UL)
#define CLK_G_EB_0_CLR_SEN_AXERA_PWM01_CLR_MASK_U32      ((uint32)0x00010000UL)
#define CLK_G_EB_0_CLR_SEN_AXERA_PWM0_CLR_MASK_U32       ((uint32)0x00008000UL)

/*sw_rst_0_clr 0x920*/
#define SW_RST_0_CLR_SEN_AXERA_PWM08_RST_CLR_MASK_U32      ((uint32)0x00800000UL)
#define SW_RST_0_CLR_SEN_AXERA_PWM07_RST_CLR_MASK_U32      ((uint32)0x00400000UL)
#define SW_RST_0_CLR_SEN_AXERA_PWM06_RST_CLR_MASK_U32      ((uint32)0x00200000UL)
#define SW_RST_0_CLR_SEN_AXERA_PWM05_RST_CLR_MASK_U32      ((uint32)0x00100000UL)
#define SW_RST_0_CLR_SEN_AXERA_PWM04_RST_CLR_MASK_U32      ((uint32)0x00080000UL)
#define SW_RST_0_CLR_SEN_AXERA_PWM03_RST_CLR_MASK_U32      ((uint32)0x00040000UL)
#define SW_RST_0_CLR_SEN_AXERA_PWM02_RST_CLR_MASK_U32      ((uint32)0x00020000UL)
#define SW_RST_0_CLR_SEN_AXERA_PWM01_RST_CLR_MASK_U32      ((uint32)0x00010000UL)
#define SW_RST_0_CLR_SEN_AXERA_PWM0_PRST_CLR_MASK_U32      ((uint32)0x00008000UL)
/*=================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
=================================================================================================*/
static inline void REG_RMW32(uint32_t address, uint32_t mask, uint32_t value)
{
    uint32_t reg_value;

    /* Step 1: Read the current register value */
    reg_value = readl(address);

    /* Step 2: Clear the bits specified by the mask */
    reg_value &= ~mask;

    /* Step 3: Set the bits specified by the value */
    reg_value |= value;

    /* Step 4: Write the updated value back to the register */
    writel(reg_value,address);
}

static inline void REG_BIT_CLEAR32(uint32_t address, uint32_t mask)
{
    uint32_t reg_value;

    /* Step 1: Read the current register value */
    reg_value = readl(address);

    /* Step 2: Clear the bits specified by the mask */
    reg_value &= ~mask;

    /* Step 3: Write the updated value back to the register */
    writel(reg_value,address);
}

static inline void REG_BIT_SET32(uint32_t address, uint32_t mask)
{
    uint32_t reg_value;

    /* Step 1: Read the current register value */
    reg_value = readl(address);

    /* Step 2: Set the bits specified by the mask */
    reg_value |= mask;

    /* Step 3: Write the updated value back to the register */
    writel(reg_value, address);
}

/*=================================================================================================
*                                       LOCAL FUNCTIONS
=================================================================================================*/
/*================================================================================================*/
/**
* @brief          CAN Clock Enable and reset of CAN controller.
*
* @param[in]      Based on configuration order list (CanControllerId).
*
*
*/
static void PWM_CLK_Enable(void)
{
#ifdef PWM_0_USED
        REG_BIT_SET32(SEN_CK_RST_CFG_CLK_G_EB_0_SET_ADDR32(),(CLK_G_EB_0_SEN_AXERA_PWM0_EB_SET_MASK_U32  ));
        #ifdef PWM_0_CH_0_USED
            REG_BIT_SET32(SEN_CK_RST_CFG_CLK_G_EB_0_SET_ADDR32(),(CLK_G_EB_0_SEN_AXERA_PWM01_EB_SET_MASK_U32  ));
        #endif
        #ifdef PWM_0_CH_1_USED
            REG_BIT_SET32(SEN_CK_RST_CFG_CLK_G_EB_0_SET_ADDR32(),(CLK_G_EB_0_SEN_AXERA_PWM02_EB_SET_MASK_U32  ));
        #endif
        #ifdef PWM_0_CH_2_USED
            REG_BIT_SET32(SEN_CK_RST_CFG_CLK_G_EB_0_SET_ADDR32(),(CLK_G_EB_0_SEN_AXERA_PWM03_EB_SET_MASK_U32  ));
        #endif
        #ifdef PWM_0_CH_3_USED
            REG_BIT_SET32(SEN_CK_RST_CFG_CLK_G_EB_0_SET_ADDR32(),(CLK_G_EB_0_SEN_AXERA_PWM04_EB_SET_MASK_U32  ));
        #endif
        #ifdef PWM_0_CH_4_USED
            REG_BIT_SET32(SEN_CK_RST_CFG_CLK_G_EB_0_SET_ADDR32(),(CLK_G_EB_0_SEN_AXERA_PWM05_EB_SET_MASK_U32  ));
        #endif
        #ifdef PWM_0_CH_5_USED
            REG_BIT_SET32(SEN_CK_RST_CFG_CLK_G_EB_0_SET_ADDR32(),(CLK_G_EB_0_SEN_AXERA_PWM06_EB_SET_MASK_U32  ));
        #endif
        #ifdef PWM_0_CH_6_USED
            REG_BIT_SET32(SEN_CK_RST_CFG_CLK_G_EB_0_SET_ADDR32(),(CLK_G_EB_0_SEN_AXERA_PWM07_EB_SET_MASK_U32  ));
        #endif
        #ifdef PWM_0_CH_7_USED
            REG_BIT_SET32(SEN_CK_RST_CFG_CLK_G_EB_0_SET_ADDR32(),(CLK_G_EB_0_SEN_AXERA_PWM08_EB_SET_MASK_U32  ));
        #endif

        REG_BIT_CLEAR32(SEN_CK_RST_CFG_SW_RST_0_CLR_ADDR32(),(SW_RST_0_CLR_SEN_AXERA_PWM0_PRST_CLR_MASK_U32));
        #ifdef PWM_0_CH_0_USED
            REG_BIT_CLEAR32(SEN_CK_RST_CFG_SW_RST_0_CLR_ADDR32(),(SW_RST_0_CLR_SEN_AXERA_PWM01_RST_CLR_MASK_U32 ));
        #endif
        #ifdef PWM_0_CH_1_USED
            REG_BIT_CLEAR32(SEN_CK_RST_CFG_SW_RST_0_CLR_ADDR32(),(SW_RST_0_CLR_SEN_AXERA_PWM02_RST_CLR_MASK_U32 ));
        #endif
        #ifdef PWM_0_CH_2_USED
            REG_BIT_CLEAR32(SEN_CK_RST_CFG_SW_RST_0_CLR_ADDR32(),(SW_RST_0_CLR_SEN_AXERA_PWM03_RST_CLR_MASK_U32 ));
        #endif
        #ifdef PWM_0_CH_3_USED
            REG_BIT_CLEAR32(SEN_CK_RST_CFG_SW_RST_0_CLR_ADDR32(),(SW_RST_0_CLR_SEN_AXERA_PWM04_RST_CLR_MASK_U32 ));
        #endif
        #ifdef PWM_0_CH_4_USED
            REG_BIT_CLEAR32(SEN_CK_RST_CFG_SW_RST_0_CLR_ADDR32(),(SW_RST_0_CLR_SEN_AXERA_PWM05_RST_CLR_MASK_U32 ));
        #endif
        #ifdef PWM_0_CH_5_USED
            REG_BIT_CLEAR32(SEN_CK_RST_CFG_SW_RST_0_CLR_ADDR32(),(SW_RST_0_CLR_SEN_AXERA_PWM06_RST_CLR_MASK_U32 ));
        #endif
        #ifdef PWM_0_CH_6_USED
            REG_BIT_CLEAR32(SEN_CK_RST_CFG_SW_RST_0_CLR_ADDR32(),(SW_RST_0_CLR_SEN_AXERA_PWM07_RST_CLR_MASK_U32 ));
        #endif
        #ifdef PWM_0_CH_7_USED
            REG_BIT_CLEAR32(SEN_CK_RST_CFG_SW_RST_0_CLR_ADDR32(),(SW_RST_0_CLR_SEN_AXERA_PWM08_RST_CLR_MASK_U32 ));
        #endif
#endif
#ifdef PWM_1_USED
        REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_PCLK_SAFE_AXERA_PWM1_EB_MASK_U32  ));
        #ifdef PWM_1_CH_0_USED
            REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_CLK_SAFE_AXERA_PWM11_EB_MASK_U32  ));
        #endif
        #ifdef PWM_1_CH_1_USED
            REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_CLK_SAFE_AXERA_PWM12_EB_MASK_U32  ));
        #endif
        #ifdef PWM_1_CH_2_USED
            REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_CLK_SAFE_AXERA_PWM13_EB_MASK_U32  ));
        #endif
        #ifdef PWM_1_CH_3_USED
            REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_CLK_SAFE_AXERA_PWM14_EB_MASK_U32  ));
        #endif
        #ifdef PWM_1_CH_4_USED
            REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_CLK_SAFE_AXERA_PWM15_EB_MASK_U32  ));
        #endif
        #ifdef PWM_1_CH_5_USED
            REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_CLK_SAFE_AXERA_PWM16_EB_MASK_U32  ));
        #endif
        #ifdef PWM_1_CH_6_USED
            REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_CLK_SAFE_AXERA_PWM17_EB_MASK_U32  ));
        #endif
        #ifdef PWM_1_CH_7_USED
            REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_CLK_SAFE_AXERA_PWM18_EB_MASK_U32  ));
        #endif

        REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_0_ADDR32(),(SW_RST_0_SAFE_AXERA_PWM1_SW_PRST_MASK_U32));
        #ifdef PWM_1_CH_0_USED
            REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_0_ADDR32(),(SW_RST_0_SAFE_AXERA_PWM11_SW_RST_MASK_U32 ));
        #endif
        #ifdef PWM_1_CH_1_USED
            REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_0_ADDR32(),(SW_RST_0_SAFE_AXERA_PWM12_SW_RST_MASK_U32 ));
        #endif
        #ifdef PWM_1_CH_2_USED
            REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_0_ADDR32(),(SW_RST_0_SAFE_AXERA_PWM13_SW_RST_MASK_U32 ));
        #endif
        #ifdef PWM_1_CH_3_USED
            REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_0_ADDR32(),(SW_RST_0_SAFE_AXERA_PWM14_SW_RST_MASK_U32 ));
        #endif
        #ifdef PWM_1_CH_4_USED
            REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_0_ADDR32(),(SW_RST_0_SAFE_AXERA_PWM15_SW_RST_MASK_U32 ));
        #endif
        #ifdef PWM_1_CH_5_USED
            REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_0_ADDR32(),(SW_RST_0_SAFE_AXERA_PWM16_SW_RST_MASK_U32 ));
        #endif
        #ifdef PWM_1_CH_6_USED
            REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_0_ADDR32(),(SW_RST_0_SAFE_AXERA_PWM17_SW_RST_MASK_U32 ));
        #endif
        #ifdef PWM_1_CH_7_USED
            REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_0_ADDR32(),(SW_RST_0_SAFE_AXERA_PWM18_SW_RST_MASK_U32 ));
        #endif
#endif

#ifdef PWM_2_USED
        REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_PCLK_SAFE_AXERA_PWM2_EB_MASK_U32  ));
        #ifdef PWM_2_CH_0_USED
            REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_CLK_SAFE_AXERA_PWM21_EB_MASK_U32  ));
        #endif
        #ifdef PWM_2_CH_1_USED
            REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_CLK_SAFE_AXERA_PWM22_EB_MASK_U32  ));
        #endif
        #ifdef PWM_2_CH_2_USED
            REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_CLK_SAFE_AXERA_PWM23_EB_MASK_U32  ));
        #endif
        #ifdef PWM_2_CH_3_USED
            REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_CLK_SAFE_AXERA_PWM24_EB_MASK_U32  ));
        #endif
        #ifdef PWM_2_CH_4_USED
            REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_CLK_SAFE_AXERA_PWM25_EB_MASK_U32  ));
        #endif
        #ifdef PWM_2_CH_5_USED
            REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_CLK_SAFE_AXERA_PWM26_EB_MASK_U32  ));
        #endif
        #ifdef PWM_2_CH_6_USED
            REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_CLK_SAFE_AXERA_PWM27_EB_MASK_U32  ));
        #endif
        #ifdef PWM_2_CH_7_USED
            REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_CLK_SAFE_AXERA_PWM28_EB_MASK_U32  ));
        #endif

        REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_0_ADDR32(),(SW_RST_0_SAFE_AXERA_PWM2_SW_PRST_MASK_U32));
        #ifdef PWM_2_CH_0_USED
            REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_0_ADDR32(),(SW_RST_0_SAFE_AXERA_PWM21_SW_RST_MASK_U32 ));
        #endif
        #ifdef PWM_2_CH_1_USED
            REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_0_ADDR32(),(SW_RST_0_SAFE_AXERA_PWM22_SW_RST_MASK_U32 ));
        #endif
        #ifdef PWM_2_CH_2_USED
            REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_0_ADDR32(),(SW_RST_0_SAFE_AXERA_PWM23_SW_RST_MASK_U32 ));
        #endif
        #ifdef PWM_2_CH_3_USED
            REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_0_ADDR32(),(SW_RST_0_SAFE_AXERA_PWM24_SW_RST_MASK_U32 ));
        #endif
        #ifdef PWM_2_CH_4_USED
            REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_0_ADDR32(),(SW_RST_0_SAFE_AXERA_PWM25_SW_RST_MASK_U32 ));
        #endif
        #ifdef PWM_2_CH_5_USED
            REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_0_ADDR32(),(SW_RST_0_SAFE_AXERA_PWM26_SW_RST_MASK_U32 ));
        #endif
        #ifdef PWM_2_CH_6_USED
            REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_0_ADDR32(),(SW_RST_0_SAFE_AXERA_PWM27_SW_RST_MASK_U32 ));
        #endif
        #ifdef PWM_2_CH_7_USED
            REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_1_ADDR32(),(SW_RST_1_SAFE_AXERA_PWM28_SW_RST_MASK_U32 ));
        #endif
#endif
}

static void PWM_CLK_Disable(void)
{
#ifdef PWM_0_USED
        REG_BIT_CLEAR32(SEN_CK_RST_CFG_CLK_G_EB_0_CLR_ADDR32(),(CLK_G_EB_0_CLR_SEN_AXERA_PWM0_CLR_MASK_U32  |
                                                                CLK_G_EB_0_CLR_SEN_AXERA_PWM01_CLR_MASK_U32 |
                                                                CLK_G_EB_0_CLR_SEN_AXERA_PWM02_CLR_MASK_U32 |
                                                                CLK_G_EB_0_CLR_SEN_AXERA_PWM03_CLR_MASK_U32 |
                                                                CLK_G_EB_0_CLR_SEN_AXERA_PWM04_CLR_MASK_U32 |
                                                                CLK_G_EB_0_CLR_SEN_AXERA_PWM05_CLR_MASK_U32 |
                                                                CLK_G_EB_0_CLR_SEN_AXERA_PWM06_CLR_MASK_U32 |
                                                                CLK_G_EB_0_CLR_SEN_AXERA_PWM07_CLR_MASK_U32 |
                                                                CLK_G_EB_0_CLR_SEN_AXERA_PWM08_CLR_MASK_U32 ));

        REG_BIT_SET32(SEN_CK_RST_CFG_SW_RST_0_SET_ADDR32(),(SW_RST_0_SEN_AXERA_PWM0_PRST_SET_MASK_U32 |
                                                            SW_RST_0_SEN_AXERA_PWM01_RST_SET_MASK_U32 |
                                                            SW_RST_0_SEN_AXERA_PWM02_RST_SET_MASK_U32 |
                                                            SW_RST_0_SEN_AXERA_PWM03_RST_SET_MASK_U32 |
                                                            SW_RST_0_SEN_AXERA_PWM04_RST_SET_MASK_U32 |
                                                            SW_RST_0_SEN_AXERA_PWM05_RST_SET_MASK_U32 |
                                                            SW_RST_0_SEN_AXERA_PWM06_RST_SET_MASK_U32 |
                                                            SW_RST_0_SEN_AXERA_PWM07_RST_SET_MASK_U32 |
                                                            SW_RST_0_SEN_AXERA_PWM08_RST_SET_MASK_U32));
#endif
#ifdef PWM_1_USED
        REG_BIT_CLEAR32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_PCLK_SAFE_AXERA_PWM1_EB_MASK_U32  |
                                                        CLK_G_EB_0_CLK_SAFE_AXERA_PWM11_EB_MASK_U32 |
                                                        CLK_G_EB_0_CLK_SAFE_AXERA_PWM12_EB_MASK_U32 |
                                                        CLK_G_EB_0_CLK_SAFE_AXERA_PWM13_EB_MASK_U32 |
                                                        CLK_G_EB_0_CLK_SAFE_AXERA_PWM14_EB_MASK_U32 |
                                                        CLK_G_EB_0_CLK_SAFE_AXERA_PWM15_EB_MASK_U32 |
                                                        CLK_G_EB_0_CLK_SAFE_AXERA_PWM16_EB_MASK_U32 |
                                                        CLK_G_EB_0_CLK_SAFE_AXERA_PWM17_EB_MASK_U32 |
                                                        CLK_G_EB_0_CLK_SAFE_AXERA_PWM18_EB_MASK_U32 ));

        REG_BIT_SET32(WRAP_CK_RST_SW_RST_0_ADDR32(),(SW_RST_0_SAFE_AXERA_PWM1_SW_PRST_MASK_U32 |
                                                        SW_RST_0_SAFE_AXERA_PWM11_SW_RST_MASK_U32 |
                                                        SW_RST_0_SAFE_AXERA_PWM12_SW_RST_MASK_U32 |
                                                        SW_RST_0_SAFE_AXERA_PWM13_SW_RST_MASK_U32 |
                                                        SW_RST_0_SAFE_AXERA_PWM14_SW_RST_MASK_U32 |
                                                        SW_RST_0_SAFE_AXERA_PWM15_SW_RST_MASK_U32 |
                                                        SW_RST_0_SAFE_AXERA_PWM16_SW_RST_MASK_U32 |
                                                        SW_RST_0_SAFE_AXERA_PWM17_SW_RST_MASK_U32 |
                                                        SW_RST_0_SAFE_AXERA_PWM18_SW_RST_MASK_U32));
#endif

#ifdef PWM_2_USED
        REG_BIT_CLEAR32(WRAP_CK_RST_CLK_G_EB_0_ADDR32(),(CLK_G_EB_0_PCLK_SAFE_AXERA_PWM2_EB_MASK_U32 |
                                                        CLK_G_EB_0_CLK_SAFE_AXERA_PWM21_EB_MASK_U32 |
                                                        CLK_G_EB_0_CLK_SAFE_AXERA_PWM22_EB_MASK_U32 |
                                                        CLK_G_EB_0_CLK_SAFE_AXERA_PWM23_EB_MASK_U32 |
                                                        CLK_G_EB_0_CLK_SAFE_AXERA_PWM24_EB_MASK_U32 |
                                                        CLK_G_EB_0_CLK_SAFE_AXERA_PWM25_EB_MASK_U32 |
                                                        CLK_G_EB_0_CLK_SAFE_AXERA_PWM26_EB_MASK_U32 |
                                                        CLK_G_EB_0_CLK_SAFE_AXERA_PWM27_EB_MASK_U32 |
                                                        CLK_G_EB_0_CLK_SAFE_AXERA_PWM28_EB_MASK_U32));

        REG_BIT_SET32(WRAP_CK_RST_SW_RST_0_ADDR32(),(SW_RST_0_SAFE_AXERA_PWM2_SW_PRST_MASK_U32 |
                                                        SW_RST_0_SAFE_AXERA_PWM21_SW_RST_MASK_U32 |
                                                        SW_RST_0_SAFE_AXERA_PWM22_SW_RST_MASK_U32 |
                                                        SW_RST_0_SAFE_AXERA_PWM23_SW_RST_MASK_U32 |
                                                        SW_RST_0_SAFE_AXERA_PWM24_SW_RST_MASK_U32 |
                                                        SW_RST_0_SAFE_AXERA_PWM25_SW_RST_MASK_U32 |
                                                        SW_RST_0_SAFE_AXERA_PWM26_SW_RST_MASK_U32 |
                                                        SW_RST_0_SAFE_AXERA_PWM27_SW_RST_MASK_U32));

        REG_BIT_SET32(WRAP_CK_RST_SW_RST_1_ADDR32(), SW_RST_1_SAFE_AXERA_PWM28_SW_RST_MASK_U32);
#endif
}


static Pwm_Ftm_ChannelType timerId2ChannelId (Pwm_Ftm_ModuleType moduleId,uint8 timerId)
{
    Pwm_Ftm_ChannelType ChannelId;
    ChannelId = (Pwm_Ftm_ChannelType)(((uint8)moduleId << 3) + timerId);
    return ChannelId;
}

static void ChannelId2timerId (Pwm_Ftm_ChannelType ChannelId,Pwm_Ftm_ModuleType* pmoduleId,uint8* ptimerId)
{
    if(ChannelId > 15)
    {
        *pmoduleId = PWM_2;
        *ptimerId = ChannelId - 16U;
    }
    else if((ChannelId > 7U) && (ChannelId <= 15U)) // PWM_1
    {
        *pmoduleId = PWM_1;
        *ptimerId = ChannelId - 8U;
    }
    else
    {
        *pmoduleId = PWM_0;
        *ptimerId = ChannelId;
    }
}
/**
 * @brief Calculate the PWM duty cycle and load counts based on the given channel ID and duty cycle.
 *
 * This function calculates the load counts for the timer registers based on the specified duty cycle
 * and the period of the given PWM channel. The calculated values are stored in the provided
 * PWMLoadCountType structure.
 *
 * @param[in] ChannelId The ID of the PWM channel for which the duty cycle is being calculated.
 * @param[in] dutyCycle The desired duty cycle value, where 0 represents 0% and PWM_FTM_DUTY_100 represents 100%.
 * @param[out] pPwmLoadSet Pointer to a PWMLoadCountType structure where the calculated load counts will be stored.
 */
static void CalculatePWMDutyCycle(Pwm_Ftm_ChannelType ChannelId,uint16 dutyCycle,PWMLoadCountType* pPwmLoadSet)
{
    Pwm_PeriodType PeriodTemp;
    uint32 TimerNLoadCountTemp, TimerNLoadCount2Temp;

    PeriodTemp = Pwm_Ftm_Period_ClkCnt[ChannelId];

    // Calculate the HIGH period (TimerNLoadCount2) based on the duty cycle and the period
    TimerNLoadCount2Temp = (uint32)(((float)dutyCycle * (float)PeriodTemp) / (float)PWM_FTM_DUTY_100);

    // Calculate the LOW period (TimerNLoadCount) by subtracting the HIGH period from the total period
    TimerNLoadCountTemp = PeriodTemp - TimerNLoadCount2Temp;
    #ifdef PWM_DEBUG
    printf("DEBUG Channel ID :%d PeriodCLKcntTemp:%x HIGH TimerNLoadCount2 :%x LOW TimerNLoadCount:%x\r\n",ChannelId,PeriodTemp,TimerNLoadCount2Temp,TimerNLoadCountTemp);
    #endif
    // Store the calculated load counts in the provided PWMLoadCountType structure
    pPwmLoadSet->TimerNLoadCount = TimerNLoadCountTemp;
    pPwmLoadSet->TimerNLoadCount2  = TimerNLoadCount2Temp;
}

/*===============================================================================================*/
/**
* @details  This function can be called from Pwm_Ftm_SetDutyCycle or Pwm_Ftm_SetPeriod and Duty or Init function.
*
* @param[in]    nFtmModule                Ftm module Id
* @param[in]    u16Duty                   Duty cycle value
* @param[in]    u16PhaseShiftValue        Phase shift value in ticks
*/

static PWM_Err_StatusType Pwm_FtmInternal_SetDutyRegs
/* @violates @ref Pwm_Ftm_C_REF_6 Identifier exceeds 31 chars. */
(
    Pwm_Ftm_ModuleType      nModuleId,
    uint8                   nTimerId,
    uint16                  u16Duty
)
{
    PWM_Err_StatusType ret =PWM_E_OK;
    PWMLoadCountType PWMLoadSetVal;
    Pwm_Ftm_ChannelType ChannelId = timerId2ChannelId(nModuleId,nTimerId);

    /*step 1: disable enable bit*/
    REG_RMW32(TIMERN_CTRL_REG_ADDR32(nModuleId,nTimerId),TIMER_N_CTL_TIMER_ENABLE_RW_MASK,0U);
    /*step 2: TimerN load count / TimerN load count2*/
    if(((uint16)0U) == u16Duty)
    {
        writel(0,TIMERN_LOAD_CNT2_ADDR32(nModuleId,nTimerId));// PRQA S 2985
    }
    else if((uint16)PWM_FTM_DUTY_100 == u16Duty)
    {
        writel(0,TIMERN_LOAD_CNT_ADDR32(nModuleId,nTimerId));// PRQA S 2985
    }
    else
    {
        CalculatePWMDutyCycle(ChannelId,u16Duty,&PWMLoadSetVal);
        writel(PWMLoadSetVal.TimerNLoadCount2,TIMERN_LOAD_CNT2_ADDR32(nModuleId,nTimerId));
        writel(PWMLoadSetVal.TimerNLoadCount,TIMERN_LOAD_CNT_ADDR32(nModuleId,nTimerId));// PRQA S 2985
        if (readl(TIMERN_LOAD_CNT_ADDR32(nModuleId,nTimerId)) != PWMLoadSetVal.TimerNLoadCount)// PRQA S 2985
        {
            ret = PWM_E_NOK;
        }
    }

    REG_RMW32(TIMERN_CTRL_REG_ADDR32(nModuleId,nTimerId),TIMER_N_CTL_TIMER_0N100PWM_EN_RW_MASK,1U << TIMER_N_CTL_TIMER_0N100PWM_EN_SHIFT); //0% 100% mode enable
    if ((readl(TIMERN_CTRL_REG_ADDR32(nModuleId,nTimerId)) & TIMER_N_CTL_TIMER_0N100PWM_EN_RW_MASK) != (1U << TIMER_N_CTL_TIMER_0N100PWM_EN_SHIFT)) {
        ret = PWM_E_NOK;
    }

    REG_RMW32(TIMERN_CTRL_REG_ADDR32(nModuleId,nTimerId),TIMER_N_CTL_TIMER_PWM_EN_RW_MASK,1U << TIMER_N_CTL_TIMER_PWM_EN_SHIFT);//PWM enable
    if ((readl(TIMERN_CTRL_REG_ADDR32(nModuleId,nTimerId)) & TIMER_N_CTL_TIMER_PWM_EN_RW_MASK) != (1U << TIMER_N_CTL_TIMER_PWM_EN_SHIFT)) {
        ret = PWM_E_NOK;
    }

    REG_RMW32(TIMERN_CTRL_REG_ADDR32(nModuleId,nTimerId),TIMER_N_CTL_TIMER_MODE_RW_MASK,1U << TIMER_N_CTL_TIMER_MODE_SHIFT); //user mode
    if ((readl(TIMERN_CTRL_REG_ADDR32(nModuleId,nTimerId)) & TIMER_N_CTL_TIMER_MODE_RW_MASK) != (1U << TIMER_N_CTL_TIMER_MODE_SHIFT)) {
        ret = PWM_E_NOK;
    }

    /*step 3: enable bit*/
    REG_RMW32(TIMERN_CTRL_REG_ADDR32(nModuleId,nTimerId),TIMER_N_CTL_TIMER_ENABLE_RW_MASK,1U);// timer enable
    if ((readl(TIMERN_CTRL_REG_ADDR32(nModuleId,nTimerId)) & TIMER_N_CTL_TIMER_ENABLE_RW_MASK) != (1U)) {
        ret = PWM_E_NOK;
    }

    return ret;
}

/*=================================================================================================
*                                       GLOBAL FUNCTIONS
=================================================================================================*/

/**
* @brief            This function initializes all internals variables of the driver.
* @details          This function will initialize with default values all Ftm submodule registers.
*                   Will loop through all Ftm channels in the configuration structure and will
*                   setup required submodules for each channel
*
* @param[in]        pFtmIpConfig     Pointer to Ftm channels configuration structure
*
* @return           void
*
*/
void  Pwm_Ftm_Init(const Pwm_Ftm_ConfigType* pFtmIpConfig)
{
    PWM_CLK_Enable();
    /* Id of Ftm Module this channel belongs to */
    Pwm_Ftm_ModuleType  u8HwModuleId;
    Pwm_Ftm_ChannelType u8HwaChannelId;

    /* Total number of used modules */
    uint8  u8NumModules;
    /* Total number of used channels */
    uint8  u8NumChannels;

    /* Default duty value */
    uint16  u16Duty;
    uint32  u32Peroid_ClkCnt;
    /* Pointer to Ftm Module configuration */
    const Pwm_Ftm_ModuleConfigType* pFtmModuleConfig = NULL_PTR;

    /* Pointer to Ftm channel configuration */
    const Pwm_Ftm_ChannelConfigType* pFtmChannelConfig = NULL_PTR;

    u8NumModules = pFtmIpConfig->nNumModules;
    u8NumChannels = pFtmIpConfig->nNumChannels;

    /* Initialize registry for all used modules */
    for (uint8 i = 0;  i < u8NumModules; i++)
    {
        /* Get pointer to configuration data of the Ftm module */
        pFtmModuleConfig = &(pFtmIpConfig->pModulesConfig[i]);

        /* Get FTM Hw module Index */
        u8HwModuleId = pFtmModuleConfig->u8FtmHwModuleId;

        #if (PWM_ENABLE_PHASE_SHIFT == STD_OFF)
        writel((uint32)0,TIMERS_SYNC_SEL_ADDR32(u8HwModuleId));
        #elif
        #endif

    }

    for (uint8 j = 0; j < u8NumChannels; j++)
    {
        pFtmChannelConfig = &(pFtmIpConfig->pChannelsConfig[j]);
        u8HwaChannelId = pFtmChannelConfig->nHwChanellId;
        if(u8HwaChannelId < 8U)
        {
            u32Peroid_ClkCnt = (uint32)((pFtmChannelConfig->DefaultPeriod * (PWM1_CLK_SEL_HZ/ 100000U)));//DefaultPeriod * 100
            Pwm_Ftm_Period_ClkCnt[u8HwaChannelId]= u32Peroid_ClkCnt;
        }
        else
        {
            u32Peroid_ClkCnt = (uint32)((pFtmChannelConfig->DefaultPeriod * (PWM2_CLK_SEL_HZ / 100000U))); //DefaultPeriod * 100
            Pwm_Ftm_Period_ClkCnt[u8HwaChannelId]=u32Peroid_ClkCnt;
        }

        u16Duty = pFtmChannelConfig->u16PwmDefaultDutyCycle;

        if(pFtmChannelConfig->LoopbackCheckEnable == (boolean)TRUE)
        {
            // PWM_Ftm_STL_Loopback_Set(u8HwaChannelId,TRUE);
        }
        if(pFtmChannelConfig->InitOutSync == (boolean)TRUE)
        {
            (void)Pwm_Ftm_SetDutyCycle(u8HwaChannelId,u16Duty);
        }
    }

}

void Pwm_Ftm_DeInit
(
    const Pwm_Ftm_ConfigType* pFtmIpConfig
)
{
        /* Id of Ftm Module this channel belongs to */
    Pwm_Ftm_ModuleType  u8HwModuleId;
    Pwm_Ftm_ChannelType u8HwaChannelId;
    /* Total number of used channels */
    uint8  u8NumChannels;

    /* Id of  this channel belongs to */
    uint8  u8HwTimerId;

    /* Pointer to Ftm channel configuration */
    const Pwm_Ftm_ChannelConfigType* pFtmChannelConfig = NULL_PTR;

    u8NumChannels = pFtmIpConfig->nNumChannels;

    for (uint8 j = 0; j < u8NumChannels; j++)
    {
        pFtmChannelConfig = &(pFtmIpConfig->pChannelsConfig[j]);
        u8HwaChannelId = pFtmChannelConfig->nHwChanellId;
        ChannelId2timerId(u8HwaChannelId,&u8HwModuleId,&u8HwTimerId);
        REG_BIT_CLEAR32(TIMERN_CTRL_REG_ADDR32(u8HwModuleId,u8HwTimerId),TIMER_N_CTL_TIMER_MASK);// PRQA S 2985
        REG_BIT_CLEAR32(TIMERN_LOAD_CNT_ADDR32(u8HwModuleId,u8HwTimerId),TIMER_N_LOAD_CNT_MASK_U32);// PRQA S 2985
        REG_BIT_CLEAR32(TIMERN_LOAD_CNT2_ADDR32(u8HwModuleId,u8HwTimerId),TIMER_N_LOAD_CNT_MASK_U32);
    }
    PWM_CLK_Disable();
}


PWM_Err_StatusType Pwm_Ftm_SetDutyCycle
(
    Pwm_Ftm_ChannelType             u8ChannelId,
    uint16                      u16DutyCycle
)
{
    uint8 timerId;
    PWM_Err_StatusType ret =PWM_E_OK;
    Pwm_Ftm_ModuleType moduleID;
    ChannelId2timerId(u8ChannelId,&moduleID,&timerId);
    ret = Pwm_FtmInternal_SetDutyRegs(moduleID,timerId,u16DutyCycle);
    return ret;
}


PWM_Err_StatusType Pwm_Ftm_SetPeriodAndDuty
(
    Pwm_Ftm_ChannelType         u8ChannelId,
    Pwm_PeriodType              SetPeriod,
    uint16                      SetDutyCycle
)
{
    PWM_Err_StatusType ret =PWM_E_OK;
    uint32 u32Peroid_ClkCnt;
    if(u8ChannelId < 8U) // PWM_0
    {
        u32Peroid_ClkCnt = (uint32)((SetPeriod * (PWM0_CLK_SEL_HZ / 1000U)));
        Pwm_Ftm_Period_ClkCnt[u8ChannelId]= u32Peroid_ClkCnt;
    }
    else if ((u8ChannelId >= 8U) && (u8ChannelId < 16U)) // PWM_1
    {
        u32Peroid_ClkCnt = (uint32)((SetPeriod * (PWM1_CLK_SEL_HZ / 1000U)));
        Pwm_Ftm_Period_ClkCnt[u8ChannelId]= u32Peroid_ClkCnt;
    }
    else // PWM_2
    {
        u32Peroid_ClkCnt = (uint32)((SetPeriod * (PWM2_CLK_SEL_HZ / 1000U)));
        Pwm_Ftm_Period_ClkCnt[u8ChannelId]=u32Peroid_ClkCnt;
    }

    ret = Pwm_Ftm_SetDutyCycle(u8ChannelId,SetDutyCycle);
    return ret;
}



