
#ifndef I2C_BARA_DW_H
#define I2C_BARA_DW_H

#include "cmn.h"
/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/

/*==================================================================================================
*                                     FILE VERSION CHECKS
==================================================================================================*/

/*==================================================================================================
*                                          CONSTANTS
==================================================================================================*/

#define I2C_E_UNINIT                ((uint8)0x01U)

#define I2C_E_INVALID_CHANNEL       ((uint8)0x02U)

#define I2C_E_INVALID_POINTER       ((uint8)0x03U)

#define I2C_E_BUSY                  ((uint8)0x04U)

#define I2C_E_INVALID_BUFFER_SIZE   ((uint8)0x05U)

#define I2C_E_TIMEOUT               ((uint8)0x06U)

#define I2C_E_STUCK                 ((uint8)0x07U)

#define I2C_E_ABRT                  ((uint8)0x08U)

#define I2C_E_NACK                  ((uint8)0x09U)

#define I2C_E_NOT_ENABLE            ((uint8)0x0AU)

#define I2C_E_OTHER                 ((uint8)0x0BU)

#if (I2C_DEV_ERROR_DETECT == STD_ON)
#define I2C_UNINIT                  ((uint8)0x01U)

#define I2C_INIT                    ((uint8)0x02U)
#endif

#define MIN(a, b) ((a) < (b) ? (a) : (b))

#define     I2C_DW_IDLE        ((uint8)0x0U)
#define     I2C_DW_CMD_SEND    ((uint8)0x01U)
#define     I2C_DW_CMD_RECV    ((uint8)0x02U)
#define     I2C_DW_CMD_ERROR   ((uint8)0x04U)
#define     I2C_DW_BUSY        ((uint8)0x08U)
#define     I2C_DW_TX_ABRT     ((uint8)0x10U)
#define     I2C_DW_NACK        ((uint8)0x20U)
#define     I2C_DW_SCL_STUCK   ((uint8)0x40U)
#define     I2C_DW_SDA_STUCK   ((uint8)0x80U)

#define I2C_DW_ERR_MASK         (I2C_DW_CMD_ERROR | I2C_DW_SCL_STUCK | I2C_DW_SDA_STUCK | I2C_DW_NACK)
#define I2C_DW_STUCK_ERR_MASK   (I2C_DW_SCL_STUCK | I2C_DW_SDA_STUCK)

#define     I2C_MSG_WRITE     ((uint8)0X0U)
#define     I2C_MSG_READ      ((uint8)0X01U)
#define     I2C_MSG_RW_MASK   ((uint8)0X01U)
#define     I2C_MSG_STOP      ((uint8)0X02U)
#define     I2C_MSG_RESTART   ((uint8)0X04U)


#define     I2C_TARGET_7BITADDR_READ_MASK           (uint32)0X00000001U
#define     I2C_TARGET_10BITADDR_READ_MASK          (uint32)0X00000100U

typedef uint8                           I2C_HwUnitType;

typedef uint16                          I2C_AddressType;

typedef uint8                           I2C_DataType;
/*==================================================================================================
*                                             ENUMS
==================================================================================================*/
typedef enum
{
    I2C_SEND_DATA       = 0x0U, /**< @brief Used to send data to a slave */
    I2C_RECEIVE_DATA    = 0x1U  /**< @brief Used to receive data from a slave */
} I2C_DataDirectionType;

/**
 * @brief Definition of the master/slave mode of an I2C hw unit
*/
typedef enum
{
    /* The channel is an I2C master */
    I2C_MASTER_MODE =   0x0U,
    /* The channel is an I2C slave */
    I2C_SLAVE_MODE  =   0x1U,
    /* The channel is both I2C master and I2C slave */
    I2C_MASTER_SLAVE =  0x2U,
    I2C_ERR_MODE
} I2C_ModeType;

typedef enum
{
    I2C_STAND_SPEED =   0X01U,  // <=100K
    I2C_FAST_SPEED =    0X02U,  // 400K ~ 1M
    I2C_HIGH_SPEED =    0x03U,  //3.4M
}I2C_SpeedType;

typedef enum
{
    I2C_ADDR_7BIT,
    I2C_ADDR_10BIT,
}I2C_ADDRBitType;

typedef enum
{
    MUTEX_I2C_Unlock = 0x0U,
    MUTEX_I2C_Lock
}I2C_MutexType;

typedef enum
{
    I2C_CH_IDLE          = 0U,  /**< @brief Status Indication I2C channel is idle */
    I2C_CH_SEND,                /**< @brief Status Indication send operation is ongoing */
    I2C_CH_RECEIVE,             /**< @brief Status Indication receiving operation is ongoing */
    I2C_CH_FINISHED,            /**< @brief Status Indication operation is finished */
    I2C_CH_ERROR_PRESENT        /**< @brief Status Indication an error is present */
} I2C_StatusType;

/*==================================================================================================
                                       DEFINES AND MACROS
==================================================================================================*/
#define  AXERA_I2C_0        0U
#define  AXERA_I2C_1        1U
#define  AXERA_I2C_2        2U
#define  AXERA_I2C_3        3U
#define  AXERA_I2C_4        4U
#define  AXERA_I2C_5        5U
#define  AXERA_I2C_6        6U
#define  AXERA_I2C_7        7U
#define  AXERA_I2C_8        8U
#define  AXERA_I2C_9        9U
#define  AXERA_I2C_10       10U

#define         AXERA_I2C_CHANNEL_NUM     11U

/*==================================================================================================
                                 STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/
typedef struct
{
    /**< @brief Buffer to receive or to transmit byte length */
    uint16                              u16Buffer_Len;
    /**< @brief Buffer to receive or to transmit Serial data */
    I2C_DataType*                       pDataBuffer;
    /**< @brief Buffer to remain receive pending byte */
    uint16                              u16Recv_Pending;
    /**< @brief  receive byte from slave device*/
    uint16                              request_bytes;
    /**< @brief  read write restart flag */
    uint8                               msg_Flag;
    /**< @brief  I2C transfer mutex */
    volatile I2C_MutexType              MutexSta;
    /**< @brief  I2C current state */
    uint8                               Curret_State;
    /**< @brief  I2C transfer multiple msg ,remain Msg num */
    uint8                               RemainMsgSeq;
} I2C_Master_RequestType;


typedef struct
{
	/** Data buffer in bytes */
	uint8		                *buf;
	/** Length of buffer in bytes */
	uint32	                    len;
	/** Flags for this message */
	uint8		                msg_flags;
}I2C_Msg_Type;

/**
* @brief   The structure contains the hardware channel configuration parameters.
*/
typedef struct
{
    I2C_SpeedType                       i2c_speed_mode;   /**< i2c_speed_mode: standrd,fast or high speed*/
    I2C_ADDRBitType                     i2c_addr_mode;
    uint16                              i2c_hcnt;
	uint16                              i2c_lcnt;
} I2C_HwChannelConfigType;

/**
 * @brief    Structure that contains I2C Hw configuration.
 * @details  It contains the information specific to one I2C Hw unit
 *
 * @implements  I2c_HwUnitConfigType_struct
 */
typedef struct
{
    /**< @brief Numeric instance value of I2C Hw Unit */
    I2C_HwUnitType            I2c_HwUnit;
    /**< @brief Structure containing the hardware specific configuration for the channel. */
    const I2C_HwChannelConfigType*   pHwChannelConfig;
} I2C_MasterConfigType;

/*==================================================================================================
                                 Config Demo VARIABLE DECLARATIONS
==================================================================================================*/

/*==================================================================================================
                                     FUNCTION PROTOTYPES
==================================================================================================*/

void I2c_Init(const I2C_MasterConfigType* pConfig);

void I2c_DeInit(const I2C_MasterConfigType* pConfig);

uint8 I2c_Write(uint8 u8Channel,I2C_AddressType SlaveAddr,uint8* dataW,uint16 num_bytes);

uint8 I2c_Read(uint8 u8Channel,I2C_AddressType SlaveAddr,uint8 RegAddr,uint8* dataR,uint16 num_read);


void I2C_Isr_main_merge(void);

void I2C_Isr_2(void);

void I2C_Isr_3(void);

void I2C_Isr_10(void);

#endif /* I2C_LPI2C_H */

