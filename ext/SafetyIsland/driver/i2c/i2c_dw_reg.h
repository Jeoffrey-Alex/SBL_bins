#ifndef REG_ESYS_I2C_H
#define REG_ESYS_I2C_H
#include "m57_chip_reg.h"

/*==================================================================================================*/
/*
* @brief        I2C clock and reset control registers
* @details      I2C clock and reset control registers
*/
/*=================================================================================================*/
#ifndef WRAP_CK_RST_CLK_G_EB_1_ADDR32
#define WRAP_CK_RST_CLK_G_EB_1_ADDR32()                 (CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB1)
#endif
#ifndef WRAP_CK_RST_CLK_G_EB_3_ADDR32
#define WRAP_CK_RST_CLK_G_EB_3_ADDR32()                 (CLK_RST_DEV_BASE + CLK_RST_DEV_CLK_G_EB3)
#endif
#ifndef WRAP_CK_RST_SW_RST_1_ADDR32
#define WRAP_CK_RST_SW_RST_1_ADDR32()                   (CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST1)
#endif
#ifndef WRAP_CK_RST_SW_RST_3_ADDR32
#define WRAP_CK_RST_SW_RST_3_ADDR32()                   (CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST3)
#endif
#ifndef WRAP_CK_RST_SW_RST_4_ADDR32
#define WRAP_CK_RST_SW_RST_4_ADDR32()                   (CLK_RST_DEV_BASE + CLK_RST_DEV_SW_RST4)
#endif

#define SW_RST_1_SAFE_I2C2_SW_PRST_MASK_U32                     ((uint32)0x04000000UL)
#define SW_RST_1_SAFE_I2C2_SW_RST_MASK_U32                      ((uint32)0x08000000UL)
#define SW_RST_1_SAFE_I2C3_SW_PRST_MASK_U32                     ((uint32)0x10000000UL)
#define SW_RST_1_SAFE_I2C3_SW_RST_MASK_U32                      ((uint32)0x20000000UL)

#define SW_RST_4_SAFE_I2C10_SW_PRST_MASK_U32                    ((uint32)0x00000020UL)
#define SW_RST_4_SAFE_I2C10_SW_RST_MASK_U32                     ((uint32)0x00000040UL)

#define CLK_G_EB_1_PCLK_SAFE_I2C2_EB_MASK_U32                   ((uint32)0x00010000UL)
#define CLK_G_EB_1_PCLK_SAFE_I2C3_EB_MASK_U32                   ((uint32)0x00020000UL)
#define CLK_G_EB_1_CLK_SAFE_I2C2_EB_MASK_U32                    ((uint32)0x00040000UL)
#define CLK_G_EB_1_CLK_SAFE_I2C3_EB_MASK_U32                    ((uint32)0x00080000UL)

#define CLK_G_EB_3_PCLK_SAFE_I2C10_EB_MASK_U32                  ((uint32)0x20000000UL)
#define CLK_G_EB_3_CLK_SAFE_I2C10_EB_MASK_U32                   ((uint32)0x40000000UL)

/*PERIPH_SYS_CK_RST_CLK_G_EB_0_SET offset 0x440*/
#define CLK_G_EB_0_SET_PERIPH_I2C8_EB_SET_MASK_U32      ((uint32)0x04000000UL)
#define CLK_G_EB_0_SET_PERIPH_I2C7_EB_SET_MASK_U32      ((uint32)0x02000000UL)
#define CLK_G_EB_0_SET_PERIPH_I2C5_EB_SET_MASK_U32      ((uint32)0x01000000UL)
#define CLK_G_EB_0_SET_PERIPH_I2C4_EB_SET_MASK_U32      ((uint32)0x00800000UL)
#define CLK_G_EB_0_SET_PCLK_PERIPH_I2C8_EB_SET_MASK_U32 ((uint32)0x00400000UL)
#define CLK_G_EB_0_SET_PCLK_PERIPH_I2C7_EB_SET_MASK_U32 ((uint32)0x00200000UL)
#define CLK_G_EB_0_SET_PCLK_PERIPH_I2C5_EB_SET_MASK_U32 ((uint32)0x00100000UL)
#define CLK_G_EB_0_SET_PCLK_PERIPH_I2C4_EB_SET_MASK_U32 ((uint32)0x00080000UL)

/*PERIPH_SYS_CK_RST_SW_RST_0_SET offset 0x520*/
#define SW_RST_0_SET_PERIPH_I2C8_RST_SET_MASK_U32      ((uint32)0x10000000UL)
#define SW_RST_0_SET_PERIPH_I2C7_RST_SET_MASK_U32      ((uint32)0x08000000UL)
#define SW_RST_0_SET_PERIPH_I2C5_RST_SET_MASK_U32      ((uint32)0x04000000UL)
#define SW_RST_0_SET_PERIPH_I2C4_RST_SET_MASK_U32      ((uint32)0x02000000UL)
#define SW_RST_0_SET_PERIPH_I2C8_PRST_SET_MASK_U32     ((uint32)0x01000000UL)
#define SW_RST_0_SET_PERIPH_I2C7_PRST_SET_MASK_U32     ((uint32)0x00800000UL)
#define SW_RST_0_SET_PERIPH_I2C5_PRST_SET_MASK_U32     ((uint32)0x00400000UL)
#define SW_RST_0_SET_PERIPH_I2C4_PRST_SET_MASK_U32     ((uint32)0x00200000UL)

/*PERIPH_SYS_CK_RST_SW_RST_0_CLR offset 0x840*/
#define CLK_G_EB_0_CLR_PERIPH_I2C8_EB_CLR_MASK_U32      ((uint32)0x04000000UL)
#define CLK_G_EB_0_CLR_PERIPH_I2C7_EB_CLR_MASK_U32      ((uint32)0x02000000UL)
#define CLK_G_EB_0_CLR_PERIPH_I2C5_EB_CLR_MASK_U32      ((uint32)0x01000000UL)
#define CLK_G_EB_0_CLR_PERIPH_I2C4_EB_CLR_MASK_U32      ((uint32)0x00800000UL)
#define CLK_G_EB_0_CLR_PCLK_PERIPH_I2C8_EB_CLR_MASK_U32 ((uint32)0x00400000UL)
#define CLK_G_EB_0_CLR_PCLK_PERIPH_I2C7_EB_CLR_MASK_U32 ((uint32)0x00200000UL)
#define CLK_G_EB_0_CLR_PCLK_PERIPH_I2C5_EB_CLR_MASK_U32 ((uint32)0x00100000UL)
#define CLK_G_EB_0_CLR_PCLK_PERIPH_I2C4_EB_CLR_MASK_U32 ((uint32)0x00080000UL)

/*PERIPH_SYS_CK_RST_SW_RST_0_CLR offset 0x920*/
#define SW_RST_0_CLR_PERIPH_I2C8_RST_CLR_MASK_U32      ((uint32)0x10000000UL)
#define SW_RST_0_CLR_PERIPH_I2C7_RST_CLR_MASK_U32      ((uint32)0x08000000UL)
#define SW_RST_0_CLR_PERIPH_I2C5_RST_CLR_MASK_U32      ((uint32)0x04000000UL)
#define SW_RST_0_CLR_PERIPH_I2C4_RST_CLR_MASK_U32      ((uint32)0x02000000UL)
#define SW_RST_0_CLR_PERIPH_I2C8_PRST_CLR_MASK_U32     ((uint32)0x01000000UL)
#define SW_RST_0_CLR_PERIPH_I2C7_PRST_CLR_MASK_U32     ((uint32)0x00800000UL)
#define SW_RST_0_CLR_PERIPH_I2C5_PRST_CLR_MASK_U32     ((uint32)0x00400000UL)
#define SW_RST_0_CLR_PERIPH_I2C4_PRST_CLR_MASK_U32     ((uint32)0x00200000UL)


/*==================================================================================================
                                       DEFINES AND MACROS
==================================================================================================*/
extern const uint32 I2C_au32BaseAddrs[AXERA_I2C_CHANNEL_NUM];

#define I2C_GET_BASE_ADDRESS(offset)            ((uint32)( I2C_au32BaseAddrs[(offset)]))

#define I2C_CON_ADDR32(offset)                  ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000000U))

#define I2C_TAR_ADDR32(offset)                  ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000004U))

#define I2C_SAR_ADDR32(offset)                  ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000008U))

#define I2C_HS_MADDR_ADDR32(offset)             ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x0000000CU))

#define I2C_DATA_CMD_ADDR32(offset)             ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000010U))

#define I2C_SS_SCL_HCNT_ADDR32(offset)           ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000014U))

#define I2C_SS_SCL_LCNT_ADDR32(offset)          ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000018U))

#define I2C_FS_SCL_HCNT_ADDR32(offset)           ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x0000001CU))

#define I2C_FS_SCL_LCNT_ADDR32(offset)          ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000020U))

#define I2C_HS_SCL_HCNT_ADDR32(offset)          ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000024U))

#define I2C_HS_SCL_LCNT_ADDR32(offset)          ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000028U))

#define I2C_INTR_STAT_ADDR32(offset)            ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x0000002CU))

#define I2C_INTR_MASK_ADDR32(offset)            ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000030U))

#define I2C_RAW_INTR_STAT_ADDR32(offset)        ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000034U))

/*Rx fifo threshold */
#define I2C_RX_TL_ADDR32(offset)                ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000038U))
/*Tx FIFO threshold*/
#define I2C_TX_TL_ADDR32(offset)                ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x0000003CU))

#define I2C_CLR_INTR_ADDR32(offset)                 ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000040U))

#define I2C_CLR_RX_OVER_ADDR32(offset)             ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000048U))
#define I2C_CLR_TX_OVER_ADDR32(offset)             ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x0000004CU))
#define I2C_CLR_TX_ABRT_ADDR32(offset)             ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000054U))
#define I2C_CLR_RX_DONE_ADDR32(offset)             ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000058U))
#define I2C_CLR_STOP_DET_ADDR32(offset)            ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000060U))

#define I2C_TX_ABRT_SOURCE_ADDR32(offset)          ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000080U))

#define I2C_ENABLE_ADDR32(offset)                   ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x0000006CU))

#define I2C_STATUS_ADDR32(offset)                   ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000070U))

#define I2C_TXFLR_ADDR32(offset)                    ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000074U))
#define I2C_RXFLR_ADDR32(offset)                    ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000078U))

#define I2C_SDA_HOLD_ADDR32(offset)                 ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x0000007CU))

#define I2C_ACK_GENERAL_CALL_ADDR32(offset)     ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x00000098U))

#define I2C_ENABLE_STATUS_ADDR32(offset)        ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x0000009CU))

#define I2C_FS_SPKLEN_ADDR32(offset)            ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x000000A0U))

#define I2C_COMP_PARAM1_ADDR32(offset)          ((uint32)(I2C_au32BaseAddrs[(offset)] + (uint32)0x000000F4U))

/*****************************************MASTER BITFIELDS*****************************************/

#define I2C_CON_MASTER_MODE_MASK_U32                            ((uint32)0x00000001U)
#define I2C_CON_MASTER_MODE_SHIFT                               ((uint8)0)

#define I2C_CON_SPEED_MASK_U32                                  ((uint32)0x00000006U)
#define I2C_CON_SPEED_SHIFT                                     ((uint8)1)

#define I2C_CON_BIT_10BITADDR_SLAVE_MASK_U32                    ((uint32)0x00000008U)
#define I2C_CON_BIT_10BITADDR_SLAVE_SHIFT                       ((uint8)3)

#define I2C_CON_BIT_10BITADDR_MASTER_MASK_U32                   ((uint32)0x00000010U)
#define I2C_CON_BIT_10BITADDR_MASTER_SHIFT                      ((uint8)4)

#define I2C_CON_RESTART_MASK_U32                                ((uint32)0x00000020U)
#define I2C_CON_RESTART_SHIFT                                   ((uint8)5)

#define I2C_CON_SLAVE_DISABLE_MASK_U32                          ((uint32)0x00000040U)
#define I2C_CON_SLAVE_DISABLE_SHIFT                             ((uint8)6)

#define I2C_CON_TX_EMPTY_MASK_U32                               ((uint32)0x00000100U)
#define I2C_CON_TX_EMPTY_SHIFT                                  ((uint8)8)

#define I2C_CON_RXFIFO_FULL_HLD_MASK_U32                        ((uint32)0x00000200U)
#define I2C_CON_RXFIFO_FULL_HLD_SHIFT                           ((uint8)9)

#define I2C_CON_STOP_DET_MASTER_MASK_U32                         ((uint32)0x00000400U)
#define I2C_CON_STOP_DET_MASTER_SHIFT                            ((uint8)10)

#define I2C_ADDR_VAILD_MASK                                      ((uint16)0xFC00)

#define I2C_TAR_DEVICEID_MASK_U32                                ((uint32)0X00002000U)
#define I2C_TAR_SPECIAL_MASK_U32                                 ((uint32)0X00000800U)
#define I2C_TAR_GC_START_MASK_U32                                ((uint32)0X00000400U)
#define I2C_TAR_MASK_BIT7_U32                                    ((uint32)0X000000FFU)
#define I2C_TAR_MASK_BIT10_U32                                   ((uint32)0X000007FFU)
#define I2C_TAR_MASK_READ_MASK

#define I2C_SAR_MASK_U32                                            ((uint32)0X000003FFU)

#define I2C_SS_SCL_HCNT_MASK_U32                                    ((uint32)0X0000FFFFU)

#define I2C_FS_SCL_LCNT_MASK_U32                                    ((uint32)0X0000FFFFU)

#define I2C_FS_SCL_HCNT_MASK_U32                                    ((uint32)0X0000FFFFU)

#define I2C_SS_SCL_LCNT_MASK_U32                                    ((uint32)0X0000FFFFU)

#define I2C_FS_SCL_HCNT_MASK_U32                                    ((uint32)0X0000FFFFU)

#define I2C_FS_SCL_LCNT_MASK_U32                                    ((uint32)0X0000FFFFU)

/*rx fifo + tx fifo*/
#define I2C_RXTX_TL_MASK_U32                                        ((uint32)0X0000000FU)

#define I2C_DATA_CMD_FIRST_DATA_MASK_U32                            ((uint32)0x00000800U)
#define I2C_DATA_CMD_RESTART_MASK_U32                               ((uint32)0x00000400U)
#define I2C_DATA_CMD_STOP_MASK_U32                                  ((uint32)0x00000200U)
#define I2C_DATA_CMD_CMD_MASK_U32                                   ((uint32)0x00000100U)
#define I2C_DATA_CMD_DAT_MASK_U32                                   ((uint32)0x000000FFU)

#define I2C_ENABLE_SMBUS_ALERT_MASK_U32                             ((uint32)0x00004000U)
#define I2C_ENABLE_SMBUS_SUSPEND_MASK_U32                           ((uint32)0x00002000U)
#define I2C_ENABLE_SMBUS_CLK_RESET_MASK_U32                         ((uint32)0x00001000U)

#define I2C_ENABLE_SDA_STUCK_RECOVERY_MASK_U32                      ((uint32)0x00000008U)
#define I2C_ENABLE_TX_CMD_BLOCK_MASK_U32                            ((uint32)0x00000004U)
#define I2C_ENABLE_ABORT_MASK_U32                                   ((uint32)0x00000002U)
#define I2C_ENABLE_EN_MASK_U32                                      ((uint32)0x00000001U)

#define I2C_STATUS_SLAVE_ADDR_VAILD_MASK_U32                         ((uint32)0x00020000U)
#define I2C_STATUS_QUICK_CMD_MASK_U32                                ((uint32)0x000010000U)
#define I2C_STATUS_SDA_STUCK_NOT_RECOV_MASK_U32                      ((uint32)0x00000800U)

#define I2C_STATUS_RFF_MASK_U32                                       ((uint32)0x00000010U)
#define I2C_STATUS_MST_ACTIVITY_MASK_U32                              ((uint32)0x00000020U)
#define I2C_STATUS_RFNE_MASK_U32                                      ((uint32)0x00000008U)
#define I2C_STATUS_TFE_MASK_U32                                       ((uint32)0x00000004U)
#define I2C_STATUS_TFNF_MASK_U32                                      ((uint32)0x00000002U)
#define I2C_STATUS_ACTIVITY_MASK_U32                                  ((uint32)0x00000001U)

#define  IC_INTR_STAT_R_RX_UNDER_MASK                                   ((uint32)0x00000001U)
#define  IC_INTR_STAT_R_RX_OVER_MASK                                    ((uint32)0x00000002U)
#define  IC_INTR_STAT_R_RX_FULL_MASK                                    ((uint32)0x00000004U)
#define  IC_INTR_STAT_R_TX_OVER_MASK                                    ((uint32)0x00000008U)
#define  IC_INTR_STAT_R_TX_EMPTY_MASK                                   ((uint32)0x00000010U)
#define  IC_INTR_STAT_R_TX_ABRT_MASK                                    ((uint32)0x00000040U)
#define  IC_INTR_STAT_R_STOP_DET_MASK                                   ((uint32)0x00000200U)

#define  IC_INTR_STAT_STOP_DET_SHIFT                                    (uint8)9U
#define  IC_INTR_TX_EMPTY_SHIFT                                         (uint8)4U

#define  IC_ENABLE_STAT_R_IC_ENABLE_MASK                               ((uint32)0x00000001U)
#define  IC_ENABLE_STAT_R_SLV_DISABLE_WHILE_BUSY_MASK                  ((uint32)0x00000002U)
#define  IC_ENABLE_STAT_R_SLV_RX_DATA_LOST_MASK                        ((uint32)0x00000004U)


/**
* @brief    I2C INTR MASK Registers bits. value 0 mask the interrupt, value 1 unmask the interrupt
* @details  Enable register bit masks.
*/
#define         IC_INTR_UNMASK_RX_UNDER                        ((uint32)0x00000001U)
#define         IC_INTR_UNMASK_RX_OVER                         ((uint32)0x00000002U)
#define         IC_INTR_UNMASK_RX_FULL                         ((uint32)0x00000004U)
#define         IC_INTR_UNMASK_TX_OVER                         ((uint32)0x00000008U)
#define         IC_INTR_UNMASK_TX_EMPTY                        ((uint32)0x00000010U)
#define         IC_INTR_UNMASK_TX_ABRT                         ((uint32)0x00000040U)
#define         IC_INTR_UNMASK_RX_DONE                         ((uint32)0x00000080U)
#define         IC_INTR_UNMASK_ACTIVITY                        ((uint32)0x00000100U)
#define         IC_INTR_UNMASK_STOP_DET                        ((uint32)0x00000200U)
#define         IC_INTR_UNMASK_START_DET                       ((uint32)0x00000400U)

#define         IC_INTR_UNMASK_RESTART_DET                     ((uint32)0x00001000U)
#define         IC_INTR_UNMASK_M_SCL_STUCK_LOW_DET             ((uint32)0x00004000U)

#define         IC_INTR_UNMASK_ALL                             ((uint32)0x00007FFFU)

#define ENABLE_TX_INT_I2C_MASTER                                                                \
	(IC_INTR_UNMASK_TX_OVER | IC_INTR_UNMASK_TX_EMPTY | IC_INTR_UNMASK_TX_ABRT)


#define ENABLE_RX_INT_I2C_MASTER                                                                \
	(IC_INTR_UNMASK_RX_UNDER | IC_INTR_UNMASK_RX_OVER | IC_INTR_UNMASK_RX_FULL)

/**
* @brief    I2C RAW INTR MASK Registers bits. value 0 mask the interrupt, value 1 unmask the interrupt
* @details  Enable register bit masks.
*/
#define         IC_RAW_INTR_STAT_RX_UNDER_MASK                              ((uint32)0x00000001U)
#define         IC_RAW_INTR_STAT_RX_OVER_MASK                               ((uint32)0x00000002U)
#define         IC_RAW_INTR_STAT_RX_FULL_MASK                               ((uint32)0x00000004U)
#define         IC_RAW_INTR_STAT_TX_OVER_MASK                               ((uint32)0x00000008U)
#define         IC_RAW_INTR_STAT_TX_EMPTY_MASK                              ((uint32)0x00000010U)
#define         IC_RAW_INTR_STAT_RD_REQ_MASK                                ((uint32)0x00000020U)
#define         IC_RAW_INTR_STAT_TX_ABRT_MASK                               ((uint32)0x00000040U)
#define         IC_RAW_INTR_STAT_RX_DONE_MASK                               ((uint32)0x00000080U)
#define         IC_RAW_INTR_STAT_ACTIVITY_MASK                              ((uint32)0x00000100U)
#define         IC_RAW_INTR_STAT_STOP_DET_MASK                              ((uint32)0x00000200U)
#define         IC_RAW_INTR_STAT_START_DET_MASK                             ((uint32)0x00000400U)
#define         IC_RAW_INTR_STAT_GEN_CALL_MASK                              ((uint32)0x00000800U)
#define         IC_RAW_INTR_STAT_RESTART_MASK                               ((uint32)0x00001000U)
#define         IC_RAW_INTR_STAT_MASTER_ON_HOLD_MASK                        ((uint32)0x00002000U)
#define         IC_RAW_INTR_STAT_STUCK_LOW_MASK                             ((uint32)0x00004000U)

#define         IC_RAW_INTR_STAT_STOP_DET_SHIFT                             ((uint8)9U)
/**
* @brief    I2C RX TL Registers bits.
* @details   I2C Receive FIFO Threshold Register bit masks.
*/
#define         IC_RX_TL_MASK                                           ((uint32)0x000000FFU)
/**
* @brief    I2C TX TL Registers bits.
* @details   I2C Transmit FIFO Threshold Register bit masks.
*/
#define         IC_TX_TL_MASK                                           ((uint32)0x000000FFU)
/**
* @brief    I2C CLR INTR Registers bits.
* @details  Clear Combined and Individual Interrupt Register bit masks.
*/
#define         IC_CLR_INTR_MASK                                        ((uint32)0x00000001U)

/* */

/**
* @brief    I2C componnet parameter Registers bits.
* @details  I2C componnet parameter Register bit masks.
*/
#define         IC_COMP_TX_BUFFER_DEPTH_MASK                                        ((uint32)0x00FF0000U)
#define         IC_COMP_TX_BUFFER_DEPTH_SHIFT                                       16U
#define         IC_COMP_RX_BUFFER_DEPTH_MASK                                        ((uint32)0x0000FF00U)
#define         IC_COMP_RX_BUFFER_DEPTH_SHIFT                                       8U
/*==================================================================================================
                                             ENUMS
==================================================================================================*/

/*==================================================================================================
                                 STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/

/*==================================================================================================
                                 GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/

/*==================================================================================================
                                     FUNCTION PROTOTYPES
==================================================================================================*/

#endif /* REG_eSys_I2C_H */

/** @} */
