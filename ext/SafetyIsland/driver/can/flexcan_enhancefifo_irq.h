#ifndef FLECCAN_ENHANCEFIFO_IRQ_H
#define FLECCAN_ENHANCEFIFO_IRQ_H
#include "flexcan.h"
#include "cmn.h"

#ifndef PRODUCT_SBL_DL
typedef struct
{
    flexcan_fd_frame_t Rx_Enhance_fifo_data;
    bool isEnhanceFIFO_BUSY;
} FlexCan_RX_EnhanceFifo_HandleType;

/* ERFIER : Enhance RX FIFO interrupt enable reg: offset addr : 0x0C10*/
/*bit 31*/
#define FLEXCAN_ERXFIFO_ERFIER_UNDERFLOW_INT_MASK_U32           ((uint32)0x80000000U)
/*bit 30*/
#define FLEXCAN_ERXFIFO_ERFIER_OVERFLOW_INT_MASK_U32            ((uint32)0x40000000U)
/*bit 29*/
#define FLEXCAN_ERXFIFO_ERFIER_WATERMARK_INT_MASK_U32           ((uint32)0x20000000U)
/*bit 28*/
#define FLEXCAN_ERXFIFO_ERFIER_DATAAVAIL_INT_MASK_U32           ((uint32)0x10000000U)

#define FLEXCAN_ERXFIFO_ERFIER_ALL_INTERRUPT_MASK               (FLEXCAN_ERXFIFO_ERFIER_UNDERFLOW_INT_MASK_U32 |\
                                                                FLEXCAN_ERXFIFO_ERFIER_OVERFLOW_INT_MASK_U32 |\
                                                                FLEXCAN_ERXFIFO_ERFIER_WATERMARK_INT_MASK_U32 |\
                                                                FLEXCAN_ERXFIFO_ERFIER_DATAAVAIL_INT_MASK_U32)

/* @brief Frames available in Enhanced Rx FIFO flag shift */
#define FLEXCAN_ENHANCED_RXFIFO_FRAME_AVAILABLE_SHIFT     (28U)
/* @brief Enhanced Rx FIFO Watermark Indication flag shift */
#define FLEXCAN_ENHANCED_RXFIFO_WATERMARK_SHIFT           (29U)
/* @brief Enhanced Rx FIFO Overflow  flag shift */
#define FLEXCAN_ENHANCED_RXFIFO_OVERFLOW_SHIFT            (30U)
/* @brief Enhanced Rx FIFO Underflow flag shift */
#define FLEXCAN_ENHANCED_RXFIFO_UNDERFLOW_SHIFT           (31U)
/*! @brief FlexCAN Enhanced Fifo Embedded RAM address offset */

#if (defined(FSL_FEATURE_FLEXCAN_HAS_FLEXIBLE_DATA_RATE) && FSL_FEATURE_FLEXCAN_HAS_FLEXIBLE_DATA_RATE)

extern FlexCan_RX_EnhanceFifo_HandleType Bara_enhanceFifoData[7];

/*CAN 0 CAN1 merge interrupt*/
void CAN_Main_Merge_Isr(void);
void CAN_2_Isr(void);
void CAN_3_Isr(void);
void CAN_4_Isr(void);
void CAN_5_Isr(void);
void CAN_6_Isr(void);

uint8_t Get_CanId_By_CANBase(CAN_Type* CanBase);
int32_t FLEXCAN_ReceiveEnhancedFifoIsrInit(CAN_Type* CanBase);
int32_t FLEXCAN_ReceiveEnhancedFifoIsrDeInit(CAN_Type* CanBase);
#endif
#endif
#endif