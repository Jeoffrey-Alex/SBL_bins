#include "flexcan_reg.h"
#include "flexcan_enhancefifo_irq.h"
#include "chip_reg.h"
#include "irqchip.h"
#include "can.h"
#include "sample_can.h"

#ifndef PRODUCT_SBL_DL
static uint32 Bara_flexcan_base[7] =
{
    (uint32)CAN0_BASE,
    (uint32)CAN1_BASE,
    (uint32)CAN2_BASE,
    (uint32)CAN3_BASE,
    (uint32)CAN4_BASE,
    (uint32)CAN5_BASE,
    (uint32)CAN6_BASE
};
/*the temp data define to fix compile error ,if user define in uplayer ,remove here*/
#ifndef PRODUCT_SBL_DL
/*the temp data used by user define in uplayer, rx enahnce fifo rx isr cb use externel define parameter*/
#ifdef EXTERN_CAN_USER_DATA
extern struct can_frame_info frame_user_define[7];
extern struct udevice gCanInfo_user_define[7];
#else
#error bara can user not define can_frame_info and udevice, please define in uplayer
#endif
#endif

extern uint32_t g_flexcan_frame_len[16];

#if (defined(FSL_FEATURE_FLEXCAN_HAS_FLEXIBLE_DATA_RATE) && FSL_FEATURE_FLEXCAN_HAS_FLEXIBLE_DATA_RATE)

FlexCan_RX_EnhanceFifo_HandleType Bara_enhanceFifoData[7] =
{
    {{{0}}, FALSE},
    {{{0}}, FALSE},
    {{{0}}, FALSE},
    {{{0}}, FALSE},
    {{{0}}, FALSE},
    {{{0}}, FALSE},
    {{{0}}, FALSE}
};

static inline void FlexCAN_SetEnhancedRxFifoIntAll(uint8 u8CtrlId, boolean enable)
{
    if ((boolean)TRUE == enable)
    {
        ((CAN_Type  *)(Bara_flexcan_base[u8CtrlId]))->ERFIER |= (uint32)(FLEXCAN_ERXFIFO_ERFIER_ALL_INTERRUPT_MASK);
    }
    else
    {
        ((CAN_Type  *)(Bara_flexcan_base[u8CtrlId]))->ERFIER &= ~(uint32)(FLEXCAN_ERXFIFO_ERFIER_ALL_INTERRUPT_MASK);
    }
}

static inline uint8 FlexCAN_GetEnhancedRxFIFOIntEnableStatusFlag(uint8 u8CtrlId, uint8 intFlag)
{
    uint32 erfierValue = 0U;
    erfierValue = ((CAN_Type  *)(Bara_flexcan_base[u8CtrlId]))->ERFIER;
    return (uint8)((erfierValue & ((uint32)1U << ((uint8)intFlag & (uint8)0x1F))) >> ((uint8)intFlag & (uint8)0x1F));
}

static uint8 FlexCAN_GetEnhancedRxFIFOStatusFlag(uint8 u8CtrlId, uint8 StatusFlag)
{
    uint32 erfsrValue = 0U;
    erfsrValue = ((CAN_Type  *)(Bara_flexcan_base[u8CtrlId]))->ERFSR;
    return (uint8)((erfsrValue & ((uint32)1U << ((uint8)StatusFlag & (uint8)0x1F))) >> ((uint8)StatusFlag & (uint8)0x1F));
}

static inline void FlexCAN_ClearEnhancedRxFifoIntStatusFlag(uint8 u8CtrlId, uint32 intFlag)
{
    ((CAN_Type  *)(Bara_flexcan_base[u8CtrlId]))->ERFSR &= ~((uint32)1U << intFlag);
}

static uint8 flexcan_dm_recv_isr(struct udevice *dev, struct can_frame_info *buf)
{
	uint8 CanCtrlId = 0;
	ssize_t ret=0;
	CanCtrlId = Get_CanId_By_CANBase((CAN_Type *)dev->plat->base);
	if(CanCtrlId == 0xFF)
	{
		ret = 0xFF;
	}
	if (Bara_enhanceFifoData[CanCtrlId].Rx_Enhance_fifo_data.id != 0){
		/* bit32 switch to bit8 */
		for (uint8 i = 0; i < (g_flexcan_frame_len[Bara_enhanceFifoData[CanCtrlId].Rx_Enhance_fifo_data.length]); i++) {
			buf->buf[i] = (uint8_t)(Bara_enhanceFifoData[CanCtrlId].Rx_Enhance_fifo_data.dataWord[i/4U] >> (8 * (3 - (i % 4U))));
		}
		buf->mode = Bara_enhanceFifoData[CanCtrlId].Rx_Enhance_fifo_data.edl;
		buf->type = Bara_enhanceFifoData[CanCtrlId].Rx_Enhance_fifo_data.type;
		buf->format = Bara_enhanceFifoData[CanCtrlId].Rx_Enhance_fifo_data.format;
		if (buf->format == E_CAN_FRAME_FORMAT_STANDARD) {
			buf->id = Bara_enhanceFifoData[CanCtrlId].Rx_Enhance_fifo_data.id >> CAN_ID_STD_SHIFT;
		} else {
			buf->id = Bara_enhanceFifoData[CanCtrlId].Rx_Enhance_fifo_data.id;
		}
		buf->len = g_flexcan_frame_len[Bara_enhanceFifoData[CanCtrlId].Rx_Enhance_fifo_data.length];

		if (buf->type == E_CAN_FRAME_TYPE_REMOTE) {
			ret = 0xff;
		} else {
			/* not support, if data length is zero CAN data frame */
			/* ret = g_flexcan_frame_len[rx_mb.length]; */
		}
        if(dev->ops->can_recv_isr_cb != NULL_PTR)
        {
            dev->ops->can_recv_isr_cb(dev->plat,buf);
        }
	}
	return ret;
}

static void FlexCAN_IRQHandlerEnhancedRxFIFO(uint8 u8CtrlId, uint32 intType)
{
    uint32_t ret = 0;
    switch (intType)
    {
        case FLEXCAN_ENHANCED_RXFIFO_FRAME_AVAILABLE_SHIFT:
        if(true == Bara_enhanceFifoData[u8CtrlId].isEnhanceFIFO_BUSY)
        {
            ret = FLEXCAN_ReadEnhancedRxFifo(((CAN_Type *)(Bara_flexcan_base[u8CtrlId])),&(Bara_enhanceFifoData[u8CtrlId].Rx_Enhance_fifo_data));
            if (kStatus_Success != ret)
            {
                return;
            }
            (void)flexcan_dm_recv_isr(&gCanInfo_user_define[u8CtrlId],&frame_user_define[u8CtrlId]);
            FlexCAN_ClearEnhancedRxFifoIntStatusFlag(u8CtrlId, intType);
            FlexCAN_ClearEnhancedRxFifoIntStatusFlag(u8CtrlId, FLEXCAN_ENHANCED_RXFIFO_WATERMARK_SHIFT);
            FlexCAN_ClearEnhancedRxFifoIntStatusFlag(u8CtrlId, FLEXCAN_ENHANCED_RXFIFO_OVERFLOW_SHIFT);
        }
        else
        {
            /*do noting*/
        }
            break;
        case FLEXCAN_ENHANCED_RXFIFO_WATERMARK_SHIFT:
            FlexCAN_ClearEnhancedRxFifoIntStatusFlag(u8CtrlId, intType);
            break;
        case FLEXCAN_ENHANCED_RXFIFO_OVERFLOW_SHIFT:
            FlexCAN_ClearEnhancedRxFifoIntStatusFlag(u8CtrlId, intType);
            break;
        case FLEXCAN_ENHANCED_RXFIFO_UNDERFLOW_SHIFT:
            FlexCAN_ClearEnhancedRxFifoIntStatusFlag(u8CtrlId, intType);
            break;
        default:
            /* Do Nothing */
            break;
    }
}

static void FlexCAN_ProcessIRQHandlerEnhancedRxFIFO(uint8 u8CtrlId)
{
    uint8 u32intType = 0U;
    /* Get the interrupts that are enabled and ready */
    for (u32intType = FLEXCAN_ENHANCED_RXFIFO_UNDERFLOW_SHIFT; u32intType >= FLEXCAN_ENHANCED_RXFIFO_FRAME_AVAILABLE_SHIFT; u32intType--)
    {
        if ((uint8)0U != FlexCAN_GetEnhancedRxFIFOStatusFlag(u8CtrlId, u32intType))
        {
            if ((uint8)0U != FlexCAN_GetEnhancedRxFIFOIntEnableStatusFlag(u8CtrlId, u32intType))
            {
                FlexCAN_IRQHandlerEnhancedRxFIFO(u8CtrlId, u32intType);
            }
        }
    }
}

/*CAN 0 CAN1 merge interrupt mask
u8CtrlId : CAN 0 -> 0 ; CAN 1 -> 1
unmask : true : disable interrupt; false : enable interrupt*/

static void CAN_Main_Merge_mask(uint8 u8CtrlId,bool mask)
{
    uint8 int_mask_can_merge = 0;
    int_mask_can_merge = (uint8)readl(TOP_SYS_GLB_CPU_BASE + TOP_SYS_GLB_INT_MASK_CAN_MERGE);
    if(u8CtrlId > 1U)
    {
        return; // Only CAN 0 and CAN 1 can be merged
    }
    if(true == mask)
    {
        int_mask_can_merge |= (1U << u8CtrlId);
        writel(int_mask_can_merge, TOP_SYS_GLB_CPU_BASE + TOP_SYS_GLB_INT_MASK_CAN_MERGE);
    }
    else
    {
        int_mask_can_merge &= ~(1U << u8CtrlId);
        writel(int_mask_can_merge, TOP_SYS_GLB_CPU_BASE + TOP_SYS_GLB_INT_MASK_CAN_MERGE);
    }
}

/*CAN 0 CAN1 merge interrupt*/
void CAN_Main_Merge_Isr(void)
{
    uint8 int_sta_can_merge = 0;
    int_sta_can_merge = (uint8)readl(TOP_SYS_GLB_CPU_BASE + TOP_SYS_GLB_INT_STA_CAN_MERGE);
    if((int_sta_can_merge & 0x01) != 0)
    {
        FlexCAN_ProcessIRQHandlerEnhancedRxFIFO(0);
    }
    else if((int_sta_can_merge & 0x02) != 0)
    {
        FlexCAN_ProcessIRQHandlerEnhancedRxFIFO(1);
    }
    else
    {
        return;
    }
}

void CAN_2_Isr(void)
{
    FlexCAN_ProcessIRQHandlerEnhancedRxFIFO(2);
}

void CAN_3_Isr(void)
{
    FlexCAN_ProcessIRQHandlerEnhancedRxFIFO(3);
}

void CAN_4_Isr(void)
{
    FlexCAN_ProcessIRQHandlerEnhancedRxFIFO(4);
}

void CAN_5_Isr(void)
{
    FlexCAN_ProcessIRQHandlerEnhancedRxFIFO(5);
}

void CAN_6_Isr(void)
{
    FlexCAN_ProcessIRQHandlerEnhancedRxFIFO(6);
}

uint8_t Get_CanId_By_CANBase(CAN_Type* CanBase)
{
    uint32 can_base_temp = (uint32) CanBase;
    for (uint8 i = 0; i < 7; i++) {
    if (Bara_flexcan_base[i] == can_base_temp) {
        return i;
    }
    }
    return 0xFF; // Return an invalid ID if not found
}

/*enabel CAN interrupt */
int32_t FLEXCAN_ReceiveEnhancedFifoIsrInit(CAN_Type* CanBase)
{
    uint8 u8CtrlId;
    u8CtrlId = Get_CanId_By_CANBase(CanBase);

    if(u8CtrlId > 6U)
    {
        return -1;
    }
    switch (u8CtrlId)
    {
        case 0:
        case 1:
            CAN_Main_Merge_mask(u8CtrlId, false);
            request_irq(80, CAN_Main_Merge_Isr);
            enable_irq(80);
            break;
        case 2:
            request_irq(21, CAN_2_Isr);
            enable_irq(21);
            break;
        case 3:
            request_irq(22, CAN_3_Isr);
            enable_irq(22);
            break;
        case 4:
            request_irq(23, CAN_4_Isr);
            enable_irq(23);
            break;
        case 5:
            request_irq(24, CAN_5_Isr);
            enable_irq(24);
            break;
        case 6:
            request_irq(25, CAN_6_Isr);
            enable_irq(25);
            break;
        default:
            break;
    }

    FlexCAN_SetEnhancedRxFifoIntAll(u8CtrlId, TRUE);
    Bara_enhanceFifoData[u8CtrlId].isEnhanceFIFO_BUSY = TRUE;

    return 0;
}

/*disable CAN interrupt */
int32_t FLEXCAN_ReceiveEnhancedFifoIsrDeInit(CAN_Type* CanBase)
{
    uint8 u8CtrlId;
    u8CtrlId = Get_CanId_By_CANBase(CanBase);
    if(u8CtrlId > 6U)
    {
        return -1;
    }

    if(u8CtrlId <= 1U)
    {
        CAN_Main_Merge_mask(u8CtrlId, true);
    }

    FlexCAN_SetEnhancedRxFifoIntAll(u8CtrlId, FALSE);
    Bara_enhanceFifoData[u8CtrlId].isEnhanceFIFO_BUSY = FALSE;
    return 0;
}

#endif
#endif