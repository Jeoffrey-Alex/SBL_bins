#ifndef PWM_FTM_H
#define PWM_FTM_H

#include "cmn.h"

/*===============================================================================================
*                                           CONSTANTS
===============================================================================================*/
extern const uint32 PWM_u32BaseAddress[];
#define PWM_GET_BASE_ADDRESS(ModuleIdx)                                         ((uint32)(PWM_u32BaseAddress[ModuleIdx]))
/**
* @{
* @brief PWM Module Registers - Configuration registers.
*/
#define TIMERN_LOAD_CNT_ADDR32(ModuleIdx,nTimerId)                             (PWM_GET_BASE_ADDRESS(ModuleIdx) + 0x0UL + (nTimerId)*0x14UL) /*Low peroid*/
#define TIMERN_CURRENT_VALUE_ADDR32(ModuleIdx,nTimerId)                        (PWM_GET_BASE_ADDRESS(ModuleIdx) + 0x4UL + (nTimerId)*0x14UL)
#define TIMERN_CTRL_REG_ADDR32(ModuleIdx,nTimerId)                             (PWM_GET_BASE_ADDRESS(ModuleIdx) + 0x8UL + (nTimerId)*0x14UL)
#define TIMERN_EOI_ADDR32(ModuleIdx,nTimerId)                                  (PWM_GET_BASE_ADDRESS(ModuleIdx) + 0x0CUL+ (nTimerId)*0x14UL)
#define TIMERN_INT_STA_ADDR32(ModuleIdx,nTimerId)                              (PWM_GET_BASE_ADDRESS(ModuleIdx) + 0x10UL+ (nTimerId)*0x14UL)
#define TIMERS_INT_STA_ADDR32(ModuleIdx)                                       (PWM_GET_BASE_ADDRESS(ModuleIdx) + 0xA0UL)
#define TIMERS_EOI_REG_ADDR32(ModuleIdx)                                       (PWM_GET_BASE_ADDRESS(ModuleIdx) + 0xA4UL)
#define TIMERS_RAW_INT_STA_ADDR32(ModuleIdx)                                   (PWM_GET_BASE_ADDRESS(ModuleIdx) + 0xA8UL)
#define TIMERS_COMP_VER(ModuleIdx)                                             (PWM_GET_BASE_ADDRESS(ModuleIdx) + 0xACUL)
#define TIMERN_LOAD_CNT2_ADDR32(ModuleIdx,nTimerId)                            (PWM_GET_BASE_ADDRESS(ModuleIdx) + 0xB0UL+ (nTimerId)*0x04UL) /*High peroid*/
#define TIMERN_PROT_LEVEL_ADDR32(ModuleIdx,nTimerId)                           (PWM_GET_BASE_ADDRESS(ModuleIdx) + 0xD0UL+ (nTimerId)*0x04UL)

#define TIMERS_SYNC_SEL_ADDR32(ModuleIdx)                                      (PWM_GET_BASE_ADDRESS(ModuleIdx) + 0xD0UL)
#define TIMERN_PHASE_ADJH_ADDR32(ModuleIdx,nTimerId)                           (PWM_GET_BASE_ADDRESS(ModuleIdx) + 0xD4UL+ (nTimerId)*0x08UL)
#define TIMERN_PHASE_ADJL_ADDR32(ModuleIdx,nTimerId)                           (PWM_GET_BASE_ADDRESS(ModuleIdx) + 0xD8UL+ (nTimerId)*0x08UL)
#define TIMERS_SYNC_LOAD_CNT_ADDR32(ModuleIdx)                                 (PWM_GET_BASE_ADDRESS(ModuleIdx) + 0x114UL)
#define TIMERS_SYNC_CTRL_REG_ADDR32(ModuleIdx)                                 (PWM_GET_BASE_ADDRESS(ModuleIdx) + 0x118UL)
#define TIMERS_SYNC_LOAD_CNT2_ADDR32(ModuleIdx)                                (PWM_GET_BASE_ADDRESS(ModuleIdx) + 0x11CUL)

#define TIMERN_LOOPBACK_RF_ADDR32(ModuleIdx,nTimerId)                          (PWM_GET_BASE_ADDRESS(ModuleIdx) + 0x13CUL+ (nTimerId)*0x04UL)

#define TIMER_WIDTH_N_U32
/**
@{
* @brief Timer N load Count
*/
#ifdef TIMER_WIDTH_N_U32
#define TIMER_N_LOAD_CNT_MASK_U32                ((uint32)(0xFFFFFFFFU))
#elif define TIMER_WIDTH_N_U16
#define TIMER_N_LOAD_CNT_MASK_U32                ((uint32)(0xFFFFU))
#elif define TIMER_WIDTH_N_U8
#define TIMER_N_LOAD_CNT_MASK_U32                ((uint32)(0xFFU))
#endif

/**
@{
* @brief Timer N Counter Value - bitfield mask and shift defines.
*/

#ifdef TIMER_WIDTH_N_U32
#define TIMER_N_CURRENT_VAL_MASK_U32                    ((uint32)(0xFFFFFFFFU))
#elif define TIMER_WIDTH_N_U16
#define TIMER_N_CURRENT_VAL_MASK_U32                    ((uint32)(0xFFFFU))
#elif define TIMER_WIDTH_N_U8
#define TIMER_N_CURRENT_VAL_MASK_U32                    ((uint32)(0xFFU))
#endif

/**
@{
* @brief    Timer Control Reg
*/
#define TIMER_N_CTL_TIMER_MASK                              ((uint32)(0x001FU))
#define TIMER_N_CTL_TIMER_0N100PWM_EN_RW_MASK               ((uint32)(0x0010U)) /*BIT4 0% 100% mode set, high vaild*/
#define TIMER_N_CTL_TIMER_0N100PWM_EN_SHIFT                 ((uint8)4U)

#define TIMER_N_CTL_TIMER_PWM_EN_RW_MASK                    ((uint32)(0x0008U))/*bit 3 PWM Enable, high vaild*/
#define TIMER_N_CTL_TIMER_PWM_EN_SHIFT                      ((uint8)3U)

#define TIMER_N_CTL_TIMER_INTERRUPT_RW_MASK                 ((uint32)(0x0004U))/*bit 2 interrupt mask, high vaild*/
#define TIMER_N_CTL_TIMER_INTERRUPT_SHIFT                   ((uint8)2U)

#define TIMER_N_CTL_TIMER_MODE_RW_MASK                      ((uint32)(0x0002U))/*bit 1: 0x1: user mode ,0x0: free mode*/
#define TIMER_N_CTL_TIMER_MODE_SHIFT                        ((uint8)1U)

#define TIMER_N_CTL_TIMER_ENABLE_RW_MASK                    ((uint32)(0x0001U))/*bit 0 timer enable,high vaild*/

/**
@{
* @brief    Timer n EOI read clear interrupt
*/
#define TIMER_N_EOI_INT_R_CLEAR_MASK                        ((uint32)(0x0001U))

/**
@{
* @brief    Timer Int Status Read 0X1: timmer n interrupt active / 0x0 timmer n interrupt inactive
*/
#define TIMER_N_INTSTA_R_MASK                               ((uint32)(0x0001U))

/**
@{
* @brief    Timers Int Status Read 0X1: all timmer interrupt active / 0x0 all timmer interrupt inactive
*/
#define TIMERS_INTSTA_R_MASK                                ((uint32)(0X00FF))

/**
@{
* @brief    Timers EOI read clear interrupt
*/
#define TIMERS_EOI_INT_R_CLEAR_MASK                         ((uint32)(0X00FF))
/**
@{
* @brief Timer N load Count2
*/
#ifdef TIMER_WIDTH_N_U32
#define TIMER_N_LOAD_CNT2_MASK_U32                ((uint32)(0xFFFFFFFFU))
#elif define TIMER_WIDTH_N_U16
#define TIMER_N_LOAD_CNT2_MASK_U32                ((uint32)(0xFFFFU))
#elif define TIMER_WIDTH_N_U8
#define TIMER_N_LOAD_CNT2_MASK_U32                ((uint32)(0xFFU))
#endif

/**
@{
* @brief PWMx_SYNC - Synchronization Register - bitfield mask and shift defines.
*/

#define TIMER_8_SYNC_SEL_MASK_U32           ((uint32)(1U<<7))
#ifndef TIMER_8_SYNC_SEL_SHIFT
#define TIMER_8_SYNC_SEL_SHIFT              ((uint32)(7U))
#endif

#define TIMER_7_SYNC_SEL_MASK_U32           ((uint32)(1U<<6))
#ifndef TIMER_7_SYNC_SEL_SHIFT
#define TIMER_7_SYNC_SEL_SHIFT              ((uint32)(6U))
#endif

#define TIMER_6_SYNC_SEL_MASK_U32           ((uint32)(1U<<5))
#ifndef TIMER_6_SYNC_SEL_SHIFT
#define TIMER_6_SYNC_SEL_SHIFT              ((uint32)(5U))
#endif

#define TIMER_5_SYNC_SEL_MASK_U32           ((uint32)(1U<<4))
#ifndef TIMER_5_SYNC_SEL_SHIFT
#define TIMER_5_SYNC_SEL_SHIFT              ((uint32)(4U))
#endif

#define TIMER_4_SYNC_SEL_MASK_U32           ((uint32)(1U<<3))
#ifndef TIMER_4_SYNC_SEL_SHIFT
#define TIMER_4_SYNC_SEL_SHIFT              ((uint32)(3U))
#endif

#define TIMER_3_SYNC_SEL_MASK_U32           ((uint32)(1U<<2))
#ifndef TIMER_3_SYNC_SEL_SHIFT
#define TIMER_3_SYNC_SEL_SHIFT              ((uint32)(2U))
#endif

#define TIMER_2_SYNC_SEL_MASK_U32           ((uint32)(1U<<1))
#ifndef TIMER_2_SYNC_SEL_SHIFT
#define TIMER_2_SYNC_SEL_SHIFT              ((uint32)(1U))
#endif

#define TIMER_1_SYNC_SEL_MASK_U32           ((uint32)(0U))

/**
@{
* @brief PWMx_loopback check
*/
#define TIMER_LOOPBACK_CHECK_ENBALE_MASK    ((uint32)(1U))
#define TIMER_LOOPBACK_ERROR_INJECT_MASK    ((uint32)(1U << 1))

/*===============================================================================================
*                                       DEFINES AND MACROS
===============================================================================================*/
#define PWM0_CLK_SEL_HZ			24000000	/* 24MHZ TO BE CONFIRM BEFORE USE*/
#define PWM1_CLK_SEL_HZ			24000000	/* 24MHZ TO BE CONFIRM BEFORE USE*/
#define PWM2_CLK_SEL_HZ			24000000	/* 24MHZ TO BE CONFIRM BEFORE USE*/

#define PWM_0 0U

#define PWM_1 1U

#define PWM_2 2U

/**
* @brief          Defines the value for the running state of each FTM channel
*/
#define PWM_CHANNEL_RUNNING         ((uint8)1)

/**
* @brief          Defines the value for the idle state of each FTM channel
*/
#define PWM_CHANNEL_IDLE            ((uint8)0)

/**
* @brief          Defines the value for the idle state of each FTM channel
*/
#define PWM_CHANNEL_OUTPUT_FORCED  ((uint8)2)

/** @brief Max period FTM module*/
#define PWM_MAX_PERIOD_FTM              ((uint32)0xFFFFFFFF)

/** @brief real period used FTM module*/
#define PWM_MAX_PERIOD_FTM_UESD         ((uint16)0xFFFF)

/**
* @brief          Defines the value for 100% duty.
*/
#define PWM_FTM_DUTY_100                ((uint16)0x8000)

/** @brief Duty cycle 50%*/
#define PWM_HALF_PERIOD_DUTY            ((uint16)0x4000)

/**
* @brief          Defines the mask for the value of (100% - 1) duty.
*/
#define PWM_FTM_UPPER_LIMIT_DUTY_MASK   ((uint16)0x7FFF)

/**
* @brief          Defines the value for 0% duty.
*/
#define PWM_FTM_DUTY_0                  ((uint16)0)

/*===============================================================================================
*                                             ENUMS
===============================================================================================*/
typedef enum{
    PWM_E_OK=0,
    PWM_E_NOK=1,
    PWM_E_PARAM_INVALID
}PWM_Err_StatusType;
/*===============================================================================================
*                                 STRUCTURES AND OTHER TYPEDEFS
===============================================================================================*/
typedef uint8 Pwm_Ftm_ChannelType;
/**
* @brief      Ftm HW module type ID
*/
typedef uint8 Pwm_Ftm_ModuleType;

typedef uint32 Pwm_PeriodType;

typedef struct {
    uint32 TimerNLoadCount;
    uint32 TimerNLoadCount2;
} PWMLoadCountType;

typedef enum
{
    /** @brief Pwm level is logic low */
    PWM_LOW = 0,
    /** @brief Pwm level is logic high */
    PWM_HIGH
} Pwm_OutputStateType;

typedef enum
{
    /** @brief One signal is generated that is aligned at the starting edge of the pwm period.
    This is the default generation mode */
    PWM_INDEPENDENT = 0,
    /** @brief Two channels are paired into two-synced output signals; for both signals the first channel defines the leading edge of the signal, second channel defines the trailing edge of the signal.*/
    PWM_PHASE_SHIFTED_SYNCED,
}Pwm_AlignmentType;

typedef struct
{
    /** @brief Ftm channel id*/
    const Pwm_Ftm_ChannelType nHwChanellId;
    /** @brief Default value for duty cycle: [0-0x8000] (0-100%) */
    const Pwm_PeriodType DefaultPeriod;
    const uint16 u16PwmDefaultDutyCycle;
    Pwm_AlignmentType AlignSet;
    boolean LoopbackCheckEnable;
    boolean InitOutSync;
    #if ((PWM_FTM_MODULE_SINGLE_INTERRUPT == STD_ON))
    boolean isIntEnable;
    pPwm_NotifyType SingleIntNotifyFunc;
    #endif
    #if (PWM_ENABLE_PHASE_SHIFT == STD_ON)
    /** @brief Default value for phase shift: [0-0xFFFE] */
    uint32 TimerNPhaseAdjH;
    uint32 TimerNPhaseAdjL;
    #endif
} Pwm_Ftm_ChannelConfigType;

typedef struct
{
    /** @brief Id value of the configured FTM module */
    const uint8 u8FtmHwModuleId;
    #if (PWM_ENABLE_PHASE_SHIFT == STD_ON)
    const uint32 SyncLoadCnt;
    /** @brief Default value for phase shift: [0-0xFFFE] */
    const uint32 TimersSyncMask;
    #endif
    #if ((PWM_INTERRUPT_SUPPORTED == STD_ON) && (PWM_FTM_MODULE_SINGLE_INTERRUPT == STD_OFF))
    pPwm_NotifyType pCombineIntNotifyFunc;
    #endif
} Pwm_Ftm_ModuleConfigType;

typedef struct
{
    /** @brief Number of Ftm modules in the Pwm configuration */
    const Pwm_Ftm_ModuleType  nNumModules;
    /** @brief Pointer to the configured channels for the Ftm Module */
    const Pwm_Ftm_ModuleConfigType (*pModulesConfig);
    /** @brief Number of Ftm channels in eacb module of the current the Pwm configuration */
    const Pwm_Ftm_ChannelType  nNumChannels;
    /** @brief Pointer to the configured channels for Ftm */
    const Pwm_Ftm_ChannelConfigType (*pChannelsConfig);
} Pwm_Ftm_ConfigType;

/*===============================================================================================
*                                     FUNCTION PROTOTYPES
===============================================================================================*/

void Pwm_Ftm_Init
(
    const Pwm_Ftm_ConfigType* pFtmIpConfig
);

void Pwm_Ftm_DeInit
(
    const Pwm_Ftm_ConfigType* pFtmIpConfig
);

PWM_Err_StatusType Pwm_Ftm_SetDutyCycle
(
    Pwm_Ftm_ChannelType         u8ChannelId,
    uint16                      u16DutyCycle
);

PWM_Err_StatusType Pwm_Ftm_SetPeriodAndDuty
(
    Pwm_Ftm_ChannelType         u8ChannelId,
    Pwm_PeriodType              SetPeriod,
    uint16                      SetDutyCycle
);


#endif  /* PWM_FTM_H */

