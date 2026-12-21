

#include "I2C.h"
#include "i2c_dw_reg.h"
#include "cmn.h"

#include "printf.h"
#include "chip_reg.h"
#include "sample_i2c.h"


#define AXERA_I2C_0_BASEADDR                    ((uint32)0x1100E000UL)      /*isp domain*/
#define AXERA_I2C_1_BASEADDR                    ((uint32)0x1100F000UL)      /*isp domain*/
#define AXERA_I2C_2_BASEADDR                    ((uint32)0x00613000UL)      /*safety domain*/
#define AXERA_I2C_3_BASEADDR                    ((uint32)0x00705000UL)      /*safety domain*/
#define AXERA_I2C_4_BASEADDR                    ((uint32)0x0E406000UL)      /*main domain*/
#define AXERA_I2C_5_BASEADDR                    ((uint32)0x0E407000UL)      /*main domain*/
#define AXERA_I2C_6_BASEADDR                    ((uint32)0x11010000UL)      /*isp domain*/
#define AXERA_I2C_7_BASEADDR                    ((uint32)0x0E415000UL)      /*main domain*/
#define AXERA_I2C_8_BASEADDR                    ((uint32)0x0E416000UL)      /*main domain*/
#define AXERA_I2C_9_BASEADDR                    ((uint32)0x0C018000UL)      /*flash domain*/
#define AXERA_I2C_10_BASEADDR                   ((uint32)0x00706000UL)      /*safety domain*/

const uint32 I2C_au32BaseAddrs[AXERA_I2C_CHANNEL_NUM] =
{
    AXERA_I2C_0_BASEADDR,
    AXERA_I2C_1_BASEADDR,
    AXERA_I2C_2_BASEADDR,
    AXERA_I2C_3_BASEADDR,
    AXERA_I2C_4_BASEADDR,
    AXERA_I2C_5_BASEADDR,
    AXERA_I2C_6_BASEADDR,
    AXERA_I2C_7_BASEADDR,
    AXERA_I2C_8_BASEADDR,
    AXERA_I2C_9_BASEADDR,
    AXERA_I2C_10_BASEADDR,
};

static I2C_Master_RequestType I2C_RequestData[AXERA_I2C_CHANNEL_NUM] = {
    /*I2C_0*/
    {
        .u16Buffer_Len = 0,
        .pDataBuffer = NULL_PTR,
        .u16Recv_Pending = 0,
        .request_bytes = 0,
        .msg_Flag = 0,
        .MutexSta = MUTEX_I2C_Unlock,
        .Curret_State = I2C_DW_IDLE,
        .RemainMsgSeq = 0
    },
    /*I2C_1*/
    {
        .u16Buffer_Len = 0,
        .pDataBuffer = NULL_PTR,
        .u16Recv_Pending = 0,
        .request_bytes = 0,
        .msg_Flag = 0,
        .MutexSta = MUTEX_I2C_Unlock,
        .Curret_State = I2C_DW_IDLE,
        .RemainMsgSeq = 0
    },
    /*I2C_2*/
    {
        .u16Buffer_Len = 0,
        .pDataBuffer = NULL_PTR,
        .u16Recv_Pending = 0,
        .request_bytes = 0,
        .msg_Flag = 0,
        .MutexSta = MUTEX_I2C_Unlock,
        .Curret_State = I2C_DW_IDLE,
        .RemainMsgSeq = 0
    },
    /*I2C_3*/
    {
        .u16Buffer_Len = 0,
        .pDataBuffer = NULL_PTR,
        .u16Recv_Pending = 0,
        .request_bytes = 0,
        .msg_Flag = 0,
        .MutexSta = MUTEX_I2C_Unlock,
        .Curret_State = I2C_DW_IDLE,
        .RemainMsgSeq = 0
    },
    /*I2C_4*/
    {
        .u16Buffer_Len = 0,
        .pDataBuffer = NULL_PTR,
        .u16Recv_Pending = 0,
        .request_bytes = 0,
        .msg_Flag = 0,
        .MutexSta = MUTEX_I2C_Unlock,
        .Curret_State = I2C_DW_IDLE,
        .RemainMsgSeq = 0
    },
    /*I2C_5*/
    {
        .u16Buffer_Len = 0,
        .pDataBuffer = NULL_PTR,
        .u16Recv_Pending = 0,
        .request_bytes = 0,
        .msg_Flag = 0,
        .MutexSta = MUTEX_I2C_Unlock,
        .Curret_State = I2C_DW_IDLE,
        .RemainMsgSeq = 0
    },
    /*I2C_6*/
    {
        .u16Buffer_Len = 0,
        .pDataBuffer = NULL_PTR,
        .u16Recv_Pending = 0,
        .request_bytes = 0,
        .msg_Flag = 0,
        .MutexSta = MUTEX_I2C_Unlock,
        .Curret_State = I2C_DW_IDLE,
        .RemainMsgSeq = 0
    },
    /*I2C_7*/
    {
        .u16Buffer_Len = 0,
        .pDataBuffer = NULL_PTR,
        .u16Recv_Pending = 0,
        .request_bytes = 0,
        .msg_Flag = 0,
        .MutexSta = MUTEX_I2C_Unlock,
        .Curret_State = I2C_DW_IDLE,
        .RemainMsgSeq = 0
    },
    /*I2C_8*/
    {
        .u16Buffer_Len = 0,
        .pDataBuffer = NULL_PTR,
        .u16Recv_Pending = 0,
        .request_bytes = 0,
        .msg_Flag = 0,
        .MutexSta = MUTEX_I2C_Unlock,
        .Curret_State = I2C_DW_IDLE,
        .RemainMsgSeq = 0
    },
    /*I2C_9*/
    {
        .u16Buffer_Len = 0,
        .pDataBuffer = NULL_PTR,
        .u16Recv_Pending = 0,
        .request_bytes = 0,
        .msg_Flag = 0,
        .MutexSta = MUTEX_I2C_Unlock,
        .Curret_State = I2C_DW_IDLE,
        .RemainMsgSeq = 0
    },
    /*I2C_10*/
    {
        .u16Buffer_Len = 0,
        .pDataBuffer = NULL_PTR,
        .u16Recv_Pending = 0,
        .request_bytes = 0,
        .msg_Flag = 0,
        .MutexSta = MUTEX_I2C_Unlock,
        .Curret_State = I2C_DW_IDLE,
        .RemainMsgSeq = 0
    },
};

#if defined (AXERA_I2C_0_USED)  || defined(AXERA_I2C_1_USED) || defined(AXERA_I2C_4_USED) || defined(AXERA_I2C_5_USED) || defined(AXERA_I2C_6_USED)|| defined(AXERA_I2C_7_USED) || defined(AXERA_I2C_8_USED) || defined(AXERA_I2C_9_USED)
static void I2C_Isr_main_merge_mask(boolean mask_usedchannel);
#endif

#ifdef I2C_DEBUG
uint8 ASK_Cnt = 0U;
uint8 Send_Cnt = 0U;
uint8 Read_Cnt = 0U;
#endif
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


static inline boolean I2C_isEnable(uint8 u8ChanIndex)
{
    uint32 I2CEnSta;
    I2CEnSta = readl(I2C_ENABLE_STATUS_ADDR32(u8ChanIndex));
    return (boolean)((I2CEnSta & IC_ENABLE_STAT_R_IC_ENABLE_MASK) ? TRUE : FALSE);
}

static inline boolean I2C_isActive(uint8 u8ChanIndex)
{
    uint32 I2CSta;
    I2CSta = readl(I2C_STATUS_ADDR32(u8ChanIndex));
    return (boolean)((I2CSta & I2C_STATUS_ACTIVITY_MASK_U32) ? TRUE : FALSE);
}

static inline boolean I2C_isTransmitFIFONotFull(uint8 u8ChanIndex)
{
    uint32 I2CSta;
    I2CSta = readl(I2C_STATUS_ADDR32(u8ChanIndex));
    return (boolean)((I2CSta & I2C_STATUS_TFNF_MASK_U32) ? TRUE : FALSE);
}

static inline boolean I2C_isReceiveFIFONotEmpty(uint8 u8ChanIndex)
{
    uint32 I2CSta;
    I2CSta = readl(I2C_STATUS_ADDR32(u8ChanIndex));
    return (boolean)((I2CSta & I2C_STATUS_RFNE_MASK_U32) ? TRUE : FALSE);
}

static inline void I2C_SpeedModeSet(uint8 u8ChanIndex,I2C_SpeedType SpeedModeSet)
{
    switch (SpeedModeSet)
    {
        case I2C_STAND_SPEED:
        REG_RMW32(I2C_CON_ADDR32(u8ChanIndex),I2C_CON_SPEED_MASK_U32,(uint32)((uint32)I2C_STAND_SPEED << I2C_CON_SPEED_SHIFT)); //PRQA S 2985
            break;
        case I2C_FAST_SPEED:
        REG_RMW32(I2C_CON_ADDR32(u8ChanIndex),I2C_CON_SPEED_MASK_U32,(uint32)((uint32)I2C_FAST_SPEED << I2C_CON_SPEED_SHIFT ));//PRQA S 2985
            break;
        case I2C_HIGH_SPEED:
        REG_RMW32(I2C_CON_ADDR32(u8ChanIndex),I2C_CON_SPEED_MASK_U32,(uint32)((uint32)I2C_HIGH_SPEED << I2C_CON_SPEED_SHIFT ));//PRQA S 2985
            break;
        default:
            /*nothing to do*/
            break;
    }
}

static inline void I2C_AddrTypeSet(uint8 u8ChanIndex,I2C_ADDRBitType AddrModeSet)
{
    switch (AddrModeSet)
    {
        case I2C_ADDR_7BIT:
        REG_BIT_CLEAR32(I2C_CON_ADDR32(u8ChanIndex),I2C_CON_BIT_10BITADDR_MASTER_MASK_U32);//PRQA S 2985
        REG_BIT_CLEAR32(I2C_CON_ADDR32(u8ChanIndex),I2C_CON_BIT_10BITADDR_SLAVE_MASK_U32);//PRQA S 2985
            break;
        case I2C_ADDR_10BIT:
        REG_BIT_SET32(I2C_CON_ADDR32(u8ChanIndex),I2C_CON_BIT_10BITADDR_MASTER_MASK_U32);//PRQA S 2985
        REG_BIT_SET32(I2C_CON_ADDR32(u8ChanIndex),I2C_CON_BIT_10BITADDR_SLAVE_MASK_U32);//PRQA S 2985
            break;
        default:
        /*nothing to do*/
            break;
    }
}

static inline void I2C_ModeSet(uint8 u8ChanIndex,I2C_ModeType ModeSet)
{
    switch (ModeSet)
    {
        case I2C_MASTER_MODE:
        REG_BIT_SET32(I2C_CON_ADDR32(u8ChanIndex),I2C_CON_MASTER_MODE_MASK_U32);//PRQA S 2985
        REG_BIT_SET32(I2C_CON_ADDR32(u8ChanIndex),I2C_CON_SLAVE_DISABLE_MASK_U32);//PRQA S 2985
            break;
        case I2C_SLAVE_MODE:
        REG_BIT_CLEAR32(I2C_CON_ADDR32(u8ChanIndex),I2C_CON_MASTER_MODE_MASK_U32);//PRQA S 2985
        REG_BIT_CLEAR32(I2C_CON_ADDR32(u8ChanIndex),I2C_CON_SLAVE_DISABLE_MASK_U32);//PRQA S 2985
            break;
        case I2C_MASTER_SLAVE:
        REG_BIT_SET32(I2C_CON_ADDR32(u8ChanIndex),I2C_CON_MASTER_MODE_MASK_U32);//PRQA S 2985
        REG_BIT_CLEAR32(I2C_CON_ADDR32(u8ChanIndex),I2C_CON_SLAVE_DISABLE_MASK_U32);//PRQA S 2985
            break;
        default:
        /*nothing to do*/
            break;
    }
}

static inline void I2C_read_tx_abrt_source_intr(uint8 u8ChanIndex,uint32* ptx_abrt_source)
{
    (*ptx_abrt_source) = I2C_TX_ABRT_SOURCE_ADDR32(u8ChanIndex);
}


static inline void I2C_clr_tx_abrt_det_intr(uint8 u8ChanIndex)
{
    (void)readl(I2C_CLR_TX_ABRT_ADDR32(u8ChanIndex));
}


static void I2C_CLK_Enable(uint8 u8ChanIndex)
{
    if(u8ChanIndex == AXERA_I2C_0)
    {
        writel(BIT(3) | BIT(0), SEN_CK_RST_CFG_CLK_G_EB_0_SET);
		writel(BIT(3) | BIT(0), SEN_CK_RST_CFG_SW_RST_0_CLR);
    }
    else if(u8ChanIndex == AXERA_I2C_1)
    {
        writel(BIT(4) | BIT(1), SEN_CK_RST_CFG_CLK_G_EB_0_SET);
		writel(BIT(4) | BIT(1), SEN_CK_RST_CFG_SW_RST_0_CLR);
    }
    else if(u8ChanIndex == AXERA_I2C_2)
    {
        REG_BIT_SET32(WRAP_CK_RST_SW_RST_1_ADDR32(),SW_RST_1_SAFE_I2C2_SW_PRST_MASK_U32);
        REG_BIT_SET32(WRAP_CK_RST_SW_RST_1_ADDR32(),SW_RST_1_SAFE_I2C2_SW_RST_MASK_U32);
        REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_1_ADDR32(),(SW_RST_1_SAFE_I2C2_SW_RST_MASK_U32 | SW_RST_1_SAFE_I2C2_SW_PRST_MASK_U32));
        REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_1_ADDR32(),(CLK_G_EB_1_CLK_SAFE_I2C2_EB_MASK_U32 | CLK_G_EB_1_PCLK_SAFE_I2C2_EB_MASK_U32));
    }
    else if(u8ChanIndex == AXERA_I2C_3)
    {
        REG_BIT_SET32(WRAP_CK_RST_SW_RST_1_ADDR32(),SW_RST_1_SAFE_I2C3_SW_PRST_MASK_U32);
        REG_BIT_SET32(WRAP_CK_RST_SW_RST_1_ADDR32(),SW_RST_1_SAFE_I2C3_SW_RST_MASK_U32);
        REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_1_ADDR32(),(SW_RST_1_SAFE_I2C3_SW_RST_MASK_U32 | SW_RST_1_SAFE_I2C3_SW_PRST_MASK_U32));
        REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_1_ADDR32(),(CLK_G_EB_1_CLK_SAFE_I2C3_EB_MASK_U32 | CLK_G_EB_1_PCLK_SAFE_I2C3_EB_MASK_U32));
    }
    else if(u8ChanIndex == AXERA_I2C_4)
    {
        writel(BIT(23) | BIT(19), PERIPH_SYS_CK_RST_CLK_G_EB_0_SET);
		writel(BIT(23) | BIT(19), PERIPH_SYS_CK_RST_SW_RST_0_CLR);
    }
    else if(u8ChanIndex == AXERA_I2C_5)
    {
        writel(BIT(24) | BIT(20), PERIPH_SYS_CK_RST_CLK_G_EB_0_SET);
		writel(BIT(24) | BIT(20), PERIPH_SYS_CK_RST_SW_RST_0_CLR);
    }
    else if(u8ChanIndex == AXERA_I2C_6)
    {
        writel(BIT(5) | BIT(2), SEN_CK_RST_CFG_CLK_G_EB_0_SET);
		writel(BIT(5) | BIT(2), SEN_CK_RST_CFG_SW_RST_0_CLR);
    }
    else if (u8ChanIndex == AXERA_I2C_7)
    {
        writel(BIT(25) | BIT(21), PERIPH_SYS_CK_RST_CLK_G_EB_0_SET);
		writel(BIT(25) | BIT(21), PERIPH_SYS_CK_RST_SW_RST_0_CLR);
    }
    else if(u8ChanIndex == AXERA_I2C_8)
    {
        writel(BIT(26) | BIT(22), PERIPH_SYS_CK_RST_CLK_G_EB_0_SET);
		writel(BIT(26) | BIT(22), PERIPH_SYS_CK_RST_SW_RST_0_CLR);
    }
    else if(u8ChanIndex == AXERA_I2C_9)
    {
        writel(BIT(10) | BIT(9), FLASH_SYS_CK_RST_G_EB_SET);
		writel(BIT(11) | BIT(10), FLASH_SYS_CK_RST_SW_RST0_CLR);
    }
    else if (u8ChanIndex == AXERA_I2C_10)
    {
        REG_BIT_SET32(WRAP_CK_RST_SW_RST_4_ADDR32(),SW_RST_4_SAFE_I2C10_SW_PRST_MASK_U32);
        REG_BIT_SET32(WRAP_CK_RST_SW_RST_4_ADDR32(),SW_RST_4_SAFE_I2C10_SW_RST_MASK_U32);
        REG_BIT_CLEAR32(WRAP_CK_RST_SW_RST_4_ADDR32(),(SW_RST_4_SAFE_I2C10_SW_PRST_MASK_U32 | SW_RST_4_SAFE_I2C10_SW_RST_MASK_U32));
        REG_BIT_SET32(WRAP_CK_RST_CLK_G_EB_3_ADDR32(),(CLK_G_EB_3_PCLK_SAFE_I2C10_EB_MASK_U32 | CLK_G_EB_3_CLK_SAFE_I2C10_EB_MASK_U32));
    }
    else
    {
        return;
    }
    /*the more channel clock clear and set to be add */
}

static void I2C_CLK_Disable(uint8 u8ChanIndex)
{
    if(u8ChanIndex == AXERA_I2C_0)
    {
        writel(BIT(3) | BIT(0), SEN_CK_RST_CFG_CLK_G_EB_0_SET);
		writel(BIT(3) | BIT(0), SEN_CK_RST_CFG_SW_RST_0_CLR);
    }
    else if(u8ChanIndex == AXERA_I2C_1)
    {
        writel(BIT(4) | BIT(1), SEN_CK_RST_CFG_CLK_G_EB_0_SET);
		writel(BIT(4) | BIT(1), SEN_CK_RST_CFG_SW_RST_0_CLR);
    }
    else if(u8ChanIndex == AXERA_I2C_2)
    {
        REG_BIT_CLEAR32(WRAP_CK_RST_CLK_G_EB_1_ADDR32(),(CLK_G_EB_1_CLK_SAFE_I2C2_EB_MASK_U32 | CLK_G_EB_1_PCLK_SAFE_I2C2_EB_MASK_U32));
    }
    else if(u8ChanIndex == AXERA_I2C_3)
    {
        REG_BIT_CLEAR32(WRAP_CK_RST_CLK_G_EB_1_ADDR32(),(CLK_G_EB_1_CLK_SAFE_I2C3_EB_MASK_U32 | CLK_G_EB_1_PCLK_SAFE_I2C3_EB_MASK_U32));
    }
    else if(u8ChanIndex == AXERA_I2C_4)
    {
        writel(BIT(23) | BIT(19), PERIPH_SYS_CK_RST_CLK_G_EB_0_CLR);
		writel(BIT(23) | BIT(19), PERIPH_SYS_CK_RST_SW_RST_0_SET);
    }
    else if(u8ChanIndex == AXERA_I2C_5)
    {
        writel(BIT(24) | BIT(20), PERIPH_SYS_CK_RST_CLK_G_EB_0_CLR);
		writel(BIT(24) | BIT(20), PERIPH_SYS_CK_RST_SW_RST_0_SET);
    }
    else if(u8ChanIndex == AXERA_I2C_6)
    {
        writel(BIT(5) | BIT(2), SEN_CK_RST_CFG_CLK_G_EB_0_SET);
		writel(BIT(5) | BIT(2), SEN_CK_RST_CFG_SW_RST_0_CLR);
    }
    else if (u8ChanIndex == AXERA_I2C_7)
    {
        writel(BIT(25) | BIT(21), PERIPH_SYS_CK_RST_CLK_G_EB_0_CLR);
		writel(BIT(25) | BIT(21), PERIPH_SYS_CK_RST_SW_RST_0_SET);
    }
    else if(u8ChanIndex == AXERA_I2C_8)
    {
        writel(BIT(26) | BIT(22), PERIPH_SYS_CK_RST_CLK_G_EB_0_CLR);
		writel(BIT(26) | BIT(22), PERIPH_SYS_CK_RST_SW_RST_0_SET);
    }
    else if(u8ChanIndex == AXERA_I2C_9)
    {
        writel(BIT(10) | BIT(9), FLASH_SYS_CK_RST_G_EB_CLR);
		writel(BIT(11) | BIT(10), FLASH_SYS_CK_RST_SW_RST0_SET);
    }
    else if (u8ChanIndex == AXERA_I2C_10)
    {
        REG_BIT_CLEAR32(WRAP_CK_RST_CLK_G_EB_3_ADDR32(),(CLK_G_EB_3_PCLK_SAFE_I2C10_EB_MASK_U32 | CLK_G_EB_3_CLK_SAFE_I2C10_EB_MASK_U32));
    }
    else
    {
        return;
    }
    /*the more channel clock clear and set to be add */
}


static void I2C_MasterModeInit(uint8 u8ChanIndex)
{
    // I2C_Reset(u8ChanIndex);
    I2C_CLK_Enable(u8ChanIndex);
    if((u8ChanIndex != AXERA_I2C_2) || (u8ChanIndex != AXERA_I2C_3) || (u8ChanIndex != AXERA_I2C_10))
    {
        #if defined (AXERA_I2C_0_USED) || defined(AXERA_I2C_1_USED) || defined(AXERA_I2C_4_USED) || defined(AXERA_I2C_5_USED) || defined(AXERA_I2C_6_USED)|| defined(AXERA_I2C_7_USED) || defined(AXERA_I2C_8_USED) || defined(AXERA_I2C_9_USED)
        I2C_Isr_main_merge_mask((boolean)FALSE);
        #endif
    }
}
#ifdef SUPPORT_SAMPLE_I2C
static void I2C_Master_Setup(uint8 u8ChanIndex,I2C_AddressType SlaveAddr)
{
    uint8 i =0U;

    const I2C_HwChannelConfigType* pHwChanConfigSet = NULL_PTR;
    for(i =0; i< AXERA_I2C_CHANNEL_CONFIG; i++)
    {
        if(u8ChanIndex == I2c_bara_ChannelConfig[i].I2c_HwUnit)
        {
            pHwChanConfigSet = I2c_bara_ChannelConfig[i].pHwChannelConfig;
        }
    }
    /*Disbale I2C*/
    REG_BIT_CLEAR32(I2C_ENABLE_ADDR32(u8ChanIndex),I2C_ENABLE_EN_MASK_U32);

    /*clear all interrupt */
    readl(I2C_CLR_INTR_ADDR32(u8ChanIndex));

    /*mask all interrupt */
    writel(I2C_INTR_MASK_ADDR32(u8ChanIndex),(uint32) 0U);

    /*Master mode set*/
    I2C_ModeSet(u8ChanIndex,I2C_MASTER_MODE);

    /*Speed Mode Set*/
    switch (pHwChanConfigSet-> i2c_speed_mode)
    {
        case I2C_STAND_SPEED:
            I2C_SpeedModeSet(u8ChanIndex,I2C_STAND_SPEED);
            writel(pHwChanConfigSet->i2c_hcnt,I2C_SS_SCL_HCNT_ADDR32(u8ChanIndex));
            writel(pHwChanConfigSet->i2c_lcnt,I2C_SS_SCL_LCNT_ADDR32(u8ChanIndex));
            writel((uint32)10U,I2C_FS_SPKLEN_ADDR32(u8ChanIndex));
            break;
        case I2C_FAST_SPEED:
            I2C_SpeedModeSet(u8ChanIndex,I2C_FAST_SPEED);
            writel(pHwChanConfigSet->i2c_hcnt,I2C_FS_SCL_HCNT_ADDR32(u8ChanIndex));
            writel(pHwChanConfigSet->i2c_lcnt,I2C_FS_SCL_LCNT_ADDR32(u8ChanIndex));
            writel((uint32)10U,I2C_FS_SPKLEN_ADDR32(u8ChanIndex));
            break;
        case I2C_HIGH_SPEED:
            I2C_SpeedModeSet(u8ChanIndex,I2C_HIGH_SPEED);
            writel(pHwChanConfigSet->i2c_hcnt,I2C_HS_SCL_HCNT_ADDR32(u8ChanIndex));
            writel(pHwChanConfigSet->i2c_lcnt,I2C_HS_SCL_LCNT_ADDR32(u8ChanIndex));
            writel((uint32)10U,I2C_FS_SPKLEN_ADDR32(u8ChanIndex));
            break;
        default:
        /*nothing to do*/
            break;
    }
    /*target addr set*/
    if(I2C_ADDR_10BIT == pHwChanConfigSet-> i2c_addr_mode)
    {
        I2C_AddrTypeSet(u8ChanIndex,I2C_ADDR_10BIT);
        SlaveAddr &= (uint16)(I2C_TAR_MASK_BIT10_U32);
    }
    else
    {
        I2C_AddrTypeSet(u8ChanIndex,I2C_ADDR_7BIT);
        SlaveAddr &= (uint16)(I2C_TAR_MASK_BIT7_U32);
    }

    writel (SlaveAddr,I2C_TAR_ADDR32(u8ChanIndex));

    //SDA hold time set 300ns SDA_RX_HOLD SDA_TX_HOLD
    writel((uint32)0x3C003CU,I2C_SDA_HOLD_ADDR32(u8ChanIndex));

    /* stop det flag  set, NOT ENABEL IN HARDWARE IP DESIGN*/
    // REG_BIT_SET32(I2C_CON_ADDR32(u8ChanIndex),I2C_CON_STOP_DET_MASTER_MASK_U32);//PRQA S 2985

    /*restart flag set*/
    REG_BIT_SET32(I2C_CON_ADDR32(u8ChanIndex),I2C_CON_RESTART_MASK_U32 );//PRQA S 2985

    /*RX_FULL whenever there is a data received, theshold for entry 1*/
    writel((uint32)0U,I2C_RX_TL_ADDR32(u8ChanIndex));

    /*TX_EMPTY interrupt is triggered only when the TX FIFO is truly empty,threshold for entry 0 */
    writel((uint32)0U,I2C_TX_TL_ADDR32(u8ChanIndex));

}
#endif

static void I2C_MasterModeDeInit(uint8 u8ChanIndex)
{
    boolean I2c_Enable_sta = 0U;
    uint16 Timeout_CNT = 20000U;

    /*Disable I2C */
    REG_BIT_CLEAR32(I2C_ENABLE_ADDR32(u8ChanIndex),I2C_ENABLE_EN_MASK_U32);
    /*mask all interrupt */
    writel((uint32) 0U,I2C_INTR_MASK_ADDR32(u8ChanIndex));
    /*clear all interrupt */
    readl(I2C_CLR_INTR_ADDR32(u8ChanIndex));

    do {
        I2c_Enable_sta = I2C_isEnable(u8ChanIndex);
        Timeout_CNT --;
        if (Timeout_CNT == 0U) {
            #ifdef I2C_DEBUG
            printf("Timeout occurred while waiting for I2C_Deint.\n");
            #endif
            break;
        }
    } while (I2c_Enable_sta == 1);
    I2C_CLK_Disable(u8ChanIndex);
    // I2C_Reset(u8ChanIndex);
}

static uint32 I2C_MasterSend(uint8 u8ChanIndex,I2C_Master_RequestType* pMasterReq)
{
    uint16 data_write_cmd = 0U;

    if((boolean)TRUE == I2C_isEnable(u8ChanIndex))
    {
        /* Nothing to send anymore, mask the interrupt */
        if(pMasterReq -> u16Buffer_Len ==0U)
        {
            REG_BIT_CLEAR32(I2C_INTR_MASK_ADDR32(u8ChanIndex),IC_INTR_UNMASK_TX_EMPTY);
            pMasterReq->Curret_State &= ~ I2C_DW_CMD_SEND;
            return E_OK;
        }

        while (((boolean)TRUE == I2C_isTransmitFIFONotFull(u8ChanIndex)) && (pMasterReq->u16Buffer_Len > 0U))
        {
            #ifdef I2C_DEBUG
            Send_Cnt ++;
            #endif
            data_write_cmd = (*pMasterReq->pDataBuffer);
            /* Send RESTART if needed */
            if(((pMasterReq -> msg_Flag) & I2C_MSG_RESTART) !=0U)
            {
                data_write_cmd |= I2C_DATA_CMD_RESTART_MASK_U32;
                pMasterReq->msg_Flag &= ~(I2C_MSG_RESTART);
            }
            /* Send STOP if needed */
            if((pMasterReq->u16Buffer_Len == 1U) && (((pMasterReq -> msg_Flag) & I2C_MSG_STOP) != 0U))
            {
                data_write_cmd |= I2C_DATA_CMD_STOP_MASK_U32;
            }

            writel(data_write_cmd,I2C_DATA_CMD_ADDR32(u8ChanIndex));

            pMasterReq ->u16Buffer_Len --;
            pMasterReq ->pDataBuffer++;
        }
        return E_OK;
    }
    else
    {
        return E_NOT_OK;
    }
}

static uint8 I2C_MasterRead(uint8 u8ChanIndex,I2C_Master_RequestType* pMasterReq)
{
   if((boolean)TRUE == I2C_isEnable(u8ChanIndex))
    {
        while (((boolean)TRUE == I2C_isReceiveFIFONotEmpty(u8ChanIndex)) && (pMasterReq->u16Buffer_Len > 0U))
        {
            #ifdef I2C_DEBUG
            Read_Cnt ++;
            #endif
            *(pMasterReq->pDataBuffer) = (uint8)readl(I2C_DATA_CMD_ADDR32(u8ChanIndex));
            pMasterReq->pDataBuffer++;
            pMasterReq->u16Buffer_Len--;
            pMasterReq->u16Recv_Pending--;
            if(pMasterReq -> u16Buffer_Len == 0U)
            {
                break;
            }
            /*Err Check add*/

        }
        /* Nothing to receive anymore */
        if(pMasterReq -> u16Buffer_Len ==0U)
        {
            // read_end_time = Mcal_GetCurrTime(TIME_USEC);
            pMasterReq->Curret_State &= ~ I2C_DW_CMD_RECV;
        }
        return E_OK;
    }
    else
    {
        return E_NOT_OK;
    }
}

static void I2C_MasterAsk(uint8 u8ChanIndex,I2C_Master_RequestType* pMasterReq)
{
    uint16 data_ask_cmd =0U;
    int tx_empty;
	int rx_empty;
	uint8 cnt;
	uint8 rx_buffer_depth;
    uint8 tx_buffer_depth;
    uint32 RxFifo_Level;
    uint32 TxFifo_Level;

    uint32 ic_comp_param_1;
    /* No more bytes to request, so command queue is no longer needed */
    if(pMasterReq->request_bytes == 0U)
    {
        REG_BIT_CLEAR32(I2C_INTR_MASK_ADDR32(u8ChanIndex),IC_INTR_UNMASK_TX_EMPTY);
        return;
    }

    ic_comp_param_1 = readl(I2C_COMP_PARAM1_ADDR32(u8ChanIndex));
    rx_buffer_depth = (uint8)(((ic_comp_param_1 & IC_COMP_RX_BUFFER_DEPTH_MASK) >> IC_COMP_RX_BUFFER_DEPTH_SHIFT) +1U);
    tx_buffer_depth = (uint8)(((ic_comp_param_1 & IC_COMP_TX_BUFFER_DEPTH_MASK) >> IC_COMP_TX_BUFFER_DEPTH_SHIFT) +1U);

    RxFifo_Level = readl(I2C_RXFLR_ADDR32(u8ChanIndex));
    TxFifo_Level = readl(I2C_TXFLR_ADDR32(u8ChanIndex));

    /* How many bytes we can actually ask */
    rx_empty = (int)(rx_buffer_depth - RxFifo_Level - (pMasterReq->u16Recv_Pending));

    tx_empty = (int)(tx_buffer_depth - TxFifo_Level);
    // PRQA S 2880 ++
    if(rx_empty < 0)
    {
        /* RX FIFO expected to be full.So don't request any bytes, yet.*/
        return ;
    }
    // PRQA S 2880 --
    cnt = (uint8)MIN(rx_buffer_depth,pMasterReq->request_bytes);
    cnt = (uint8)MIN((uint8)MIN(tx_empty,rx_empty),cnt);
    while (cnt > 0U)
    {
        #ifdef I2C_DEBUG
        ASK_Cnt ++;
        #endif
        data_ask_cmd = (uint16)I2C_DATA_CMD_CMD_MASK_U32; // CMD mask =1 ,master read command
        /* Send RESTART if needed */
        if(((pMasterReq -> msg_Flag) & I2C_MSG_RESTART) != 0U)
        {
            data_ask_cmd |= I2C_DATA_CMD_RESTART_MASK_U32;
            pMasterReq->msg_Flag &= ~(I2C_MSG_RESTART);
        }
        /* After receiving the last byte, send STOP if needed */
        if((pMasterReq->request_bytes == 1U) && ((pMasterReq -> msg_Flag) & I2C_MSG_STOP) != 0U)
        {
            data_ask_cmd |= I2C_DATA_CMD_STOP_MASK_U32;
        }

        writel(data_ask_cmd,I2C_DATA_CMD_ADDR32(u8ChanIndex));

        /*Err check add */

        pMasterReq ->request_bytes--;
        pMasterReq->u16Recv_Pending++;
        cnt --;
    }
}

static void I2C_MasterTransferComplete(uint8 u8ChanIndex,I2C_Master_RequestType* pMasterReq)
{
    writel(I2C_INTR_MASK_ADDR32(u8ChanIndex),(uint32) 0U);
    (void)readl(I2C_CLR_INTR_ADDR32(u8ChanIndex));
    pMasterReq->u16Buffer_Len =0U;
    pMasterReq->pDataBuffer = NULL_PTR;
    pMasterReq->u16Recv_Pending = 0U;
    pMasterReq->request_bytes = 0U;
    pMasterReq->msg_Flag = 0U;
    pMasterReq->MutexSta = MUTEX_I2C_Unlock;
    pMasterReq->Curret_State = I2C_DW_IDLE;
    if(FALSE == I2C_isActive(u8ChanIndex))
    {
        /*Disable I2C */
        REG_BIT_CLEAR32(I2C_ENABLE_ADDR32(u8ChanIndex),I2C_ENABLE_EN_MASK_U32);
    }
    else
    {
        #ifdef I2C_DEBUG
        printf("I2C %d is BUSY after transfer complete\r\n",u8ChanIndex);
        #endif
    }
    #ifdef I2C_DEBUG
    printf("I2C %d TransferComplete\r\n",u8ChanIndex);
    #endif
}

/**
 * Causes of an interrupt:
 *   - Transfer is aborted
 *   - Transmit FIFO is empty
 *   - Transmit FIFO has overflowed
 *   - Receive FIFO is full
 *   - Receive FIFO has overflowed
 *   - Received FIFO has underrun
 *   - Transmit data is required (tx_req)
 *   - Receive data is available (rx_avail)
*/

static void I2C_MasterInterruptHandle(uint8 u8ChanIndex,I2C_Master_RequestType* pMasterReq,uint32* pRetVal)
{
    uint32 intr_stat;
    *pRetVal = E_NOT_OK;
    intr_stat = (uint32)readl(I2C_INTR_STAT_ADDR32(u8ChanIndex));
    intr_stat = (uint16)intr_stat & 0xFFFF;

    if(((IC_INTR_STAT_R_RX_UNDER_MASK | IC_INTR_STAT_R_RX_OVER_MASK | IC_INTR_STAT_R_TX_OVER_MASK ) & intr_stat) != 0U)
    {
        pMasterReq->Curret_State = I2C_DW_CMD_ERROR;
        /*Err Check add */

        *pRetVal = E_NOT_OK;
        I2C_MasterTransferComplete(u8ChanIndex,pMasterReq);
        return ;
    }

    /* Check if the TX ABRT interrupt */
    if ((intr_stat & IC_INTR_STAT_R_TX_ABRT_MASK) != 0U)
    {
        pMasterReq->Curret_State = I2C_DW_TX_ABRT;
        I2C_read_tx_abrt_source_intr(u8ChanIndex,pRetVal);
        I2C_clr_tx_abrt_det_intr(u8ChanIndex);
        I2C_MasterTransferComplete(u8ChanIndex,pMasterReq);
        return ;
    }

    /* Check if the RX FIFO reached threshold */
    if ((intr_stat & IC_INTR_STAT_R_RX_FULL_MASK) != 0U)
    {
        *pRetVal = I2C_MasterRead(u8ChanIndex,pMasterReq);
    }

    if ((intr_stat & IC_INTR_STAT_R_TX_EMPTY_MASK) != 0U)
    {
        if((pMasterReq->msg_Flag & I2C_MSG_RW_MASK) == (uint8)I2C_MSG_WRITE )
        {
            *pRetVal = I2C_MasterSend(u8ChanIndex,pMasterReq);
        }
        else
        {
            I2C_MasterAsk(u8ChanIndex,pMasterReq);
        }
    }
}

static void I2C_Master_Recover(uint8 u8ChanIndex)
{
 (void )u8ChanIndex;
}


static uint8 I2C_MasterTransfer(uint8 u8ChanIndex,I2C_AddressType SlaveAddr,I2C_Msg_Type* pMsgs, uint8 num_msgs)
{
    I2C_Msg_Type *pCurrent_msg = pMsgs;
    uint8 msg_left = num_msgs;
    uint8 pflags;
    uint32 MutexTimeoutVal;
    uint32 TimeoutVal;
    if(NULL_PTR == pMsgs || num_msgs ==0U)
    {
        return I2C_E_INVALID_POINTER;
    }
    TimeoutVal = (uint32)I2C_TIMEOUT_US;
    MutexTimeoutVal = (uint32)I2C_TIMEOUT_MUTEX;

    while(I2C_RequestData[u8ChanIndex].MutexSta == MUTEX_I2C_Lock)
    {
        if(MutexTimeoutVal == 0U)
        {
            return I2C_E_TIMEOUT;
        }
        MutexTimeoutVal--;
    }

    /* check if the state is sda/scl stuck at low state */
    if ((I2C_DW_STUCK_ERR_MASK & I2C_RequestData[u8ChanIndex].Curret_State) != 0U)
    {
        /* try to recovery */
        I2C_Master_Recover(u8ChanIndex);
        /*Time out */
        I2C_RequestData[u8ChanIndex].Curret_State = I2C_DW_IDLE;
    }

    /* First step, check if busy*/
    if ((boolean)TRUE == I2C_isActive(u8ChanIndex))
    {
        #ifdef I2C_DEBUG
        printf("I2C %d is BUSY \r\n",u8ChanIndex);
        #endif
        return I2C_E_BUSY;
    }

    I2C_RequestData[u8ChanIndex].Curret_State |= I2C_DW_BUSY;
#ifdef SUPPORT_SAMPLE_I2C
    I2C_Master_Setup(u8ChanIndex,SlaveAddr);
#endif
    /*enable I2C */
    REG_BIT_SET32(I2C_ENABLE_ADDR32(u8ChanIndex),I2C_ENABLE_EN_MASK_U32);

    while (msg_left > 0U)
    {
        I2C_RequestData[u8ChanIndex].MutexSta = MUTEX_I2C_Lock;

		/* Workaround for I2C scanner as DW HW does not support 0 byte transfers.*/
		if ((pCurrent_msg->len == 0U) && (pCurrent_msg->buf != NULL_PTR)) {
			pCurrent_msg->len = 1U;
		}

        pflags = I2C_RequestData[u8ChanIndex].msg_Flag;

        I2C_RequestData[u8ChanIndex].pDataBuffer = pCurrent_msg->buf;
		I2C_RequestData[u8ChanIndex].u16Buffer_Len = (uint16)pCurrent_msg->len;
		I2C_RequestData[u8ChanIndex].msg_Flag = pCurrent_msg->msg_flags;
		I2C_RequestData[u8ChanIndex].u16Recv_Pending = 0U;
        I2C_RequestData[u8ChanIndex].RemainMsgSeq = msg_left;
        /* Need to RESTART if changing transfer direction */
        if((pflags & I2C_MSG_RW_MASK) != (I2C_RequestData[u8ChanIndex].msg_Flag & I2C_MSG_RW_MASK))
        {
            I2C_RequestData[u8ChanIndex].msg_Flag |= I2C_MSG_RESTART;
        }

        I2C_RequestData[u8ChanIndex].Curret_State &= ~(I2C_DW_CMD_SEND | I2C_DW_CMD_RECV);

        if ((I2C_RequestData[u8ChanIndex].msg_Flag & I2C_MSG_RW_MASK ) == I2C_MSG_WRITE)
        {
            I2C_RequestData[u8ChanIndex].Curret_State |= I2C_DW_CMD_SEND;
            I2C_RequestData[u8ChanIndex].request_bytes =0U;
        }
        else
        {
            I2C_RequestData[u8ChanIndex].Curret_State |= I2C_DW_CMD_RECV;
            I2C_RequestData[u8ChanIndex].request_bytes =I2C_RequestData[u8ChanIndex].u16Buffer_Len;
        }
        /* Enable necessary interrupts */
        uint16 intr_unmask = (uint16)(ENABLE_TX_INT_I2C_MASTER | ENABLE_RX_INT_I2C_MASTER);
        REG_BIT_SET32(I2C_INTR_MASK_ADDR32(u8ChanIndex),intr_unmask);
        /* Wait for transfer to be done */
        if ((I2C_RequestData[u8ChanIndex].msg_Flag & I2C_MSG_RW_MASK ) == I2C_MSG_WRITE)
        {
            while ((( I2C_RequestData[u8ChanIndex].Curret_State & I2C_DW_CMD_SEND) != 0U) )
            {
                if(TimeoutVal == 0U)
                {
                    return I2C_E_TIMEOUT;
                }
                TimeoutVal --;

            }
        }
        else
        {
            while ((( I2C_RequestData[u8ChanIndex].Curret_State & I2C_DW_CMD_RECV) != 0U) )
            {
                if(TimeoutVal == 0U)
                {
                    return I2C_E_TIMEOUT;
                }
                TimeoutVal --;
            }
        }
        pCurrent_msg ++;
		msg_left --;
        I2C_RequestData[u8ChanIndex].RemainMsgSeq = msg_left;
        if((I2C_RequestData[u8ChanIndex].Curret_State) & I2C_DW_ERR_MASK )
        {
            return I2C_E_STUCK;
        }
        if(I2C_RequestData[u8ChanIndex].RemainMsgSeq == 0U)
        {
            I2C_MasterTransferComplete(u8ChanIndex,&I2C_RequestData[u8ChanIndex]);
            #ifdef I2C_DEBUG
            printf("Curret_State transfer complete :%x write_start_time:%d write_end_time :%d read_start_time: %d read_end_time: %d\r\n",I2C_RequestData[u8ChanIndex].Curret_State,write_start_time,write_end_time,read_start_time,read_end_time);
            #endif
        }
    }
    return E_OK;
}


#define I2C_INT_MASK_0  (1 << 0)  // bit0: I2C_0 interrupt

#define I2C_INT_MASK_1  (1 << 1)  // bit1: I2C_1 interrupt

#define I2C_INT_MASK_6  (1 << 2)  // bit2: I2C_6 interrupt

#define I2C_INT_MASK_4  (1 << 3)  // bit3: I2C_4 interrupt

#define I2C_INT_MASK_5  (1 << 4)  // bit4: I2C_5 interrupt

#define I2C_INT_MASK_7  (1 << 5)  // bit5: I2C_7 interrupt

#define I2C_INT_MASK_8  (1 << 6)  // bit6: I2C_8 interrupt


#define I2C_INT_MASK_9  (1 << 7)  // bit7: I2C_9 interrupt

#if defined (AXERA_I2C_0_USED)  || defined(AXERA_I2C_1_USED) || defined(AXERA_I2C_4_USED) || defined(AXERA_I2C_5_USED) || defined(AXERA_I2C_6_USED)|| defined(AXERA_I2C_7_USED) || defined(AXERA_I2C_8_USED) || defined(AXERA_I2C_9_USED)

static void I2C_Isr_main_merge_mask(boolean mask_usedchannel)
{
    uint32 int_mask_i2c_merge_mask = 0U;
    // offset 0x21C int_mask_i2c_merge
    if(mask == TRUE)
    {
        #if defined (AXERA_I2C_0_USED)
        int_mask_i2c_merge_mask |= (uint32)(I2C_INT_MASK_0);
        #endif
        #if defined (AXERA_I2C_1_USED)
        int_mask_i2c_merge_mask |= (uint32)(I2C_INT_MASK_1);
        #endif
        #if defined (AXERA_I2C_6_USED)
        int_mask_i2c_merge_mask |= (uint32)(I2C_INT_MASK_6);
        #endif
        #if defined (AXERA_I2C_4_USED)
        int_mask_i2c_merge_mask |= (uint32)(I2C_INT_MASK_4);
        #endif
        #if defined (AXERA_I2C_5_USED)
        int_mask_i2c_merge_mask |= (uint32)(I2C_INT_MASK_5);
        #endif
        #if defined (AXERA_I2C_7_USED)
        int_mask_i2c_merge_mask |= (uint32)(I2C_INT_MASK_7);
        #endif
        #if defined (AXERA_I2C_8_USED)
        int_mask_i2c_merge_mask |= (uint32)(I2C_INT_MASK_8);
        #endif
        #if defined (AXERA_I2C_9_USED)
        int_mask_i2c_merge_mask |= (uint32)(I2C_INT_MASK_9);
        #endif
    }
    else
    {
        #if defined (AXERA_I2C_0_USED)
        int_mask_i2c_merge_mask &= ~(uint32)(I2C_INT_MASK_0);
        #endif
        #if defined (AXERA_I2C_1_USED)
        int_mask_i2c_merge_mask &= ~(uint32)(I2C_INT_MASK_1);
        #endif
        #if defined (AXERA_I2C_6_USED)
        int_mask_i2c_merge_mask &= ~(uint32)(I2C_INT_MASK_6);
        #endif
        #if defined (AXERA_I2C_4_USED)
        int_mask_i2c_merge_mask &= ~(uint32)(I2C_INT_MASK_4);
        #endif
        #if defined (AXERA_I2C_5_USED)
        int_mask_i2c_merge_mask &= ~(uint32)(I2C_INT_MASK_5);
        #endif
        #if defined (AXERA_I2C_7_USED)
        int_mask_i2c_merge_mask &= ~(uint32)(I2C_INT_MASK_7);
        #endif
        #if defined (AXERA_I2C_8_USED)
        int_mask_i2c_merge_mask &= ~(uint32)(I2C_INT_MASK_8);
        #endif
        #if defined (AXERA_I2C_9_USED)
        int_mask_i2c_merge_mask &= ~(uint32)(I2C_INT_MASK_9);
        #endif // umask used channel
    }
    writel(int_mask_i2c_merge_mask,TOP_SYS_GLB_CPU_BASE + TOP_SYS_GLB_INT_MASK_I2C_MERGE);
}
#endif

void I2C_Isr_main_merge(void)
{
    uint8 i2c_master_channel_irq = 0U;
    uint8 int_sta_i2c_merge = 0U;
    // offset 0x218 int_sta_i2c_merge
    int_sta_i2c_merge = (uint8)readl(TOP_SYS_GLB_CPU_BASE + TOP_SYS_GLB_INT_STA_I2C_MERGE);

    if ((int_sta_i2c_merge & I2C_INT_MASK_0) != 0)
    {
        i2c_master_channel_irq = AXERA_I2C_0;
    }
    else if ((int_sta_i2c_merge & I2C_INT_MASK_1) != 0)
    {
        i2c_master_channel_irq = AXERA_I2C_1;
    }
    else if ((int_sta_i2c_merge & I2C_INT_MASK_6) != 0)
    {
        i2c_master_channel_irq = AXERA_I2C_6;
    }
    else if ((int_sta_i2c_merge & I2C_INT_MASK_4) != 0)
    {
        i2c_master_channel_irq = AXERA_I2C_4;
    }
    else if ((int_sta_i2c_merge & I2C_INT_MASK_5) != 0)
    {
        i2c_master_channel_irq = AXERA_I2C_5;
    }
    else if ((int_sta_i2c_merge & I2C_INT_MASK_7) != 0)
    {
        i2c_master_channel_irq = AXERA_I2C_7;
    }
    else if ((int_sta_i2c_merge & I2C_INT_MASK_8) != 0)
    {
        i2c_master_channel_irq = AXERA_I2C_8;
    }
    else if ((int_sta_i2c_merge & I2C_INT_MASK_9) != 0)
    {
        i2c_master_channel_irq = AXERA_I2C_9;
    }
    else
    {
        return; // No I2C interrupt detected
    }
    I2C_MasterInterruptHandle(i2c_master_channel_irq,&I2C_RequestData[i2c_master_channel_irq],NULL_PTR);
}


void I2C_Isr_2(void)
{
    I2C_MasterInterruptHandle(AXERA_I2C_2,&I2C_RequestData[AXERA_I2C_2],NULL_PTR);
}

void I2C_Isr_3(void)
{
    I2C_MasterInterruptHandle(AXERA_I2C_3,&I2C_RequestData[AXERA_I2C_3],NULL_PTR);
}

void I2C_Isr_10(void)
{
    I2C_MasterInterruptHandle(AXERA_I2C_10,&I2C_RequestData[AXERA_I2C_10],NULL_PTR);
}

void I2c_Init(const I2C_MasterConfigType* pConfig)
{
    uint8 i = 0U;
    for(i =0; i< AXERA_I2C_CHANNEL_CONFIG; i++)
    {
        I2C_MasterModeInit(pConfig[i].I2c_HwUnit);
    }
}

void I2c_DeInit(const I2C_MasterConfigType* pConfig)
{
    I2C_MasterModeDeInit(pConfig->I2c_HwUnit);
}

uint8 I2c_Write(uint8 u8Channel,I2C_AddressType SlaveAddr,uint8* dataW,uint16 num_bytes)
{
    uint8 tempReturn;
    static I2C_Msg_Type i2c_write_msg[1];
    i2c_write_msg[0].buf = dataW;
    i2c_write_msg[0].len = num_bytes;
    i2c_write_msg[0].msg_flags =  I2C_MSG_WRITE | I2C_MSG_STOP;

    tempReturn = I2C_MasterTransfer(u8Channel,SlaveAddr,i2c_write_msg,1);

    return tempReturn;
}

uint8 I2c_Read(uint8 u8Channel,I2C_AddressType SlaveAddr,uint8 RegAddr,uint8* dataR,uint16 num_read)
{
    uint8 tempReturn;
    static I2C_Msg_Type i2c_read_msg[2];
    i2c_read_msg[0].buf = &RegAddr;
    i2c_read_msg[0].len = 1;
    i2c_read_msg[0].msg_flags =I2C_MSG_WRITE;

    i2c_read_msg[1].buf = dataR;
    i2c_read_msg[1].len = num_read;
    i2c_read_msg[1].msg_flags =I2C_MSG_READ | I2C_MSG_STOP;

    tempReturn = I2C_MasterTransfer(u8Channel,SlaveAddr,&i2c_read_msg[0],2);

    return tempReturn;
}

