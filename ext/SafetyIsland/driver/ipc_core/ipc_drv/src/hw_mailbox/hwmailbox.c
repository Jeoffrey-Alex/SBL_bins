#ifdef __cplusplus
extern "C" {
#endif
/*==================================================================================================
*                                        INCLUDE FILES
* 1) system and project includes
* 2) needed interfaces from external units
* 3) internal and external interfaces from this unit
==================================================================================================*/
#include "cmn.h"
#include "core.h"
#include "hwmailbox.h"
#include "Ipc.h"
/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/

/*==================================================================================================
*                                     FILE VERSION CHECKS
==================================================================================================*/

/*==================================================================================================
*                                      GLOBAL VARIABLES
==================================================================================================*/

/*==================================================================================================
*                          LOCAL TYPEDEFS (STRUCTURES, UNIONS, ENUMS)
==================================================================================================*/

/*==================================================================================================
*                                       LOCAL MACROS
==================================================================================================*/


#define mbox_base_addr          (0x6a0000)

#define sys_common_addr         (0x600000)

#define MBOX_RST_BIT            (19)
#define MBOX_CLK_EB_BIT         (9)
#define MBOX_RST_OFFSET         (0x128)
#define MBOX_CLK_OFFSET         (0x48)

#define IRQ_STATUS              (0xF00)
#define IRQ_RAW_STST            (0xF04)
#define IRQ_CLR                 (0xF08)
#define IRQ_MASK                (0xF0c)
#define DATA_REG                (0x0)
#define INFO_REG                (0x200)
#define STAT_REG                (0x400)

#define SLOT_OFFSET             (2)
#define SLOT_MASK               (0x3F)

#define DST_OFFSET              (28)

#define NORMAL_BIT              (0)
#define ERR_SLV_BIT             (1)
#define RD_EMPTY_BIT            (2)
#define WR_FULL_BIT             (3)
#define DONE_BIT                (4)

#define SLOT_NML_BIT            (8)
#define SLOT_ERR_BIT            (16)
#define SLOT_DONE_BIT           (24)

#define SLOT_NUM_MASK           (0x3F)
#define LOCK_BIT_CHECK_OFFSET   (3)
#define LOCK_BIT_OFFSET         (4)
#define MASTER_ID_MASK          (0x7)
#define MBOX_R_CORE1_ID         (1)
#define MBOX_R_CORE2_ID         (2)
#define MBOX_MAX_LEN            (32)

#define MBOX_CORE0_MASTER_ID    (3)
#define MBOX_CORE1_MASTER_ID    (4)

#define MBOX_MASTERID_MAX       (4)
#define NO_KERNEL_MBOX_TEST     (1)


#define REG_READ32(addr) readl(addr)
#define REG_WRITE32(addr, val) writel(val, addr)
#define Mcal_GetCoreID GetCoreID


/*==================================================================================================
*                                      LOCAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      LOCAL VARIABLES
==================================================================================================*/

/*==================================================================================================
*                                      GLOBAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/

static int (*irq_callback[MBOX_CHANNEL_NUM])(int mbox_slot, uint32* data, uint32 len);
static int (*err_irq_callback)(int error_slot, uint32 error_type);
static void mbox_resv_data(uint32* data, uint32 len, uint32 channel_idx);

/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/

static uint32 mbox_reg_readl(uint32 offset) {
    uint32 val;
    if (offset >= IRQ_STATUS) {
        if (Mcal_GetCoreID() == Core_ID_0) {
            offset |= (MBOX_CORE0_MASTER_ID << 4);
        } else {
            offset |= (MBOX_CORE1_MASTER_ID << 4);
        }
    }
    val = REG_READ32(mbox_base_addr + offset);
    return val;
}

static void mbox_reg_writel(uint32 offset, uint32 val) {
    if (offset >= IRQ_STATUS) {
        if (Mcal_GetCoreID() == Core_ID_0) {
            offset |= (MBOX_CORE0_MASTER_ID << 4);
        } else {
            offset |= (MBOX_CORE1_MASTER_ID << 4);
        }
    }
    REG_WRITE32(mbox_base_addr + offset, val);
}

/* todo: return code can change to bool type */
static int mbox_channel_has_lock(uint32 channel_idx, uint32 timeout_count, int* master_id) {
    uint32 val;
    uint32 lock_bit;

    do {
        val = mbox_reg_readl(STAT_REG + (channel_idx << SLOT_OFFSET));
        lock_bit = val & BIT(LOCK_BIT_CHECK_OFFSET);
        if (!lock_bit) {
            /* lock this slot by sw */
            if (Mcal_GetCoreID() == Core_ID_0) {
                mbox_reg_writel(STAT_REG + (channel_idx << SLOT_OFFSET), BIT(LOCK_BIT_OFFSET)|MBOX_CORE0_MASTER_ID);
            } else {
                mbox_reg_writel(STAT_REG + (channel_idx << SLOT_OFFSET), BIT(LOCK_BIT_OFFSET)|MBOX_CORE1_MASTER_ID);
            }

            return 1;
        }
    } while(timeout_count--);

    if (master_id) {
        *master_id = val & MASTER_ID_MASK;
    }
    return 0;
}

static int mbox_send_data(uint32 channel_idx, uint32 len, uint32* data) {
    uint32 i;
    for (i = 0; i < len / 4; i++) {
        mbox_reg_writel(DATA_REG + (channel_idx << SLOT_OFFSET), *(data + i));
    }

    return 0;
}

static void mbox_irq_trigger(uint32 channel_idx, uint32 len, uint32 dst) {
    mbox_reg_writel(INFO_REG + (channel_idx << SLOT_OFFSET), (dst << DST_OFFSET) | (len));
}

static void mbox_resv_data(uint32* data, uint32 len, uint32 channel_idx) {
    uint32 i;
    for (i = 0; i < len/4; i++) {
        *(data + i) = mbox_reg_readl(DATA_REG + (channel_idx << SLOT_OFFSET));
    }
}

/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/
/*================================================================================================*/
/**
* @brief          Ipc mailbox error callback register api
* @details        Use this api to register, when mailbox's error irq is raised, callback funxtion will
*                   inform error state
* @param[in]      cb: error callback function
*
* @retval         void
*
* @pre
* @post
*
* @implements
* @api
*
*/
void mbox_error_irq_register(int (*cb)(int error_slot, uint32 error_type)) {
    err_irq_callback = cb;
}

/*================================================================================================*/
/**
* @brief          Ipc mailbox callback register api
* @details        Use this api to register mailbox function, when this mailbox slot get new data, this callback function
*                 will transfer message to user
* @param[in]      idx: mailbox slot index
* @param[in]      cb: mailbox irq callback function
*
* @retval         void
*
* @pre
* @post
*
* @implements
* @api
*
*/
int IpcMboxIrqRegister(int idx, int (*cb)(int mbox_slot, uint32* data, uint32 len)) {
    if (idx > MBOX_CHANNEL_NUM) {
        return MBOX_ERROR;
    }

    if(irq_callback[idx] != 0){
        return MBOX_ERROR;
    }

    irq_callback[idx] = cb;
    return MBOX_NO_ERROR;
}
/*================================================================================================*/
/**
* @brief          Ipc mailbox callback unregister api
* @details        Use this api to unregister mailbox function
* @param[in]      idx: mailbox slot index
*
* @retval         void
*
* @pre
* @post
*
* @implements
* @api
*
*/
int IpcMboxIrqUnregister(int idx) {
    if (idx > MBOX_CHANNEL_NUM) {
        return MBOX_NO_ERROR;
    }
    irq_callback[idx] = NULL_PTR;
    return MBOX_NO_ERROR;
}
/*================================================================================================*/
/**
* @brief          Ipc mailbox hard interrupt handler function
* @details        this function use to handler mailbox's irq state.
* @param[in]      void;
*
* @retval         void;
*
* @pre
* @post
*
* @implements
* @api
*
*/
void IpcMboxHandler(void)
{
    uint32 val;
    //uint32 val_raw;
    uint32 infor_data;
    uint32 idx;
    uint32 len;
    //int ret;
    uint8 data[MBOX_MAX_LEN];

    /* irq status read */
    val = mbox_reg_readl(IRQ_STATUS);
    if (!(val & 0x1f)) {
        if (err_irq_callback) {
            err_irq_callback(-1, ENTER_IRQ_NO_IRQ_STATUS);
        }
        return;
    }

    /* normal irq */
    do{
        if (val & 0x1) {
            idx = (val >> 8) & 0x7f;
            if (idx > MBOX_CHANNEL_NUM) {
                mbox_reg_writel(IRQ_CLR, 0x1);
                if (err_irq_callback) {
                    err_irq_callback(idx, NORMAL_IRQ_SLOT_IDX_OUTRANGE);
                }
                break;
            }
            infor_data = mbox_reg_readl(INFO_REG + (idx << SLOT_OFFSET));
            len = infor_data & 0xff;

            // len = 0 is legal arg
            if (len > MBOX_MAX_LEN) {
                mbox_reg_writel(IRQ_CLR, 0x1);
                if (err_irq_callback) {
                    err_irq_callback(idx, DATA_LEN_OUTRANGE);
                }
                break;
            }

            /* handle data */
            mbox_resv_data((uint32*)data, len, idx);
            if (irq_callback[idx]) {
                (*irq_callback[idx])(idx, (uint32*)data, len);
            }
        }
    } while(0);

    do{
        /* done irq */
        if (val & 0x10) {
            mbox_reg_writel(IRQ_CLR, 0x10);// clear done irq
            idx = (val >> 24) & 0x7f;
            if (idx > MBOX_CHANNEL_NUM) {
                if (err_irq_callback) {
                    err_irq_callback(idx, DONE_IRQ_SLOT_IDX_OUTRANGE);
                }
                break;
            }
            /* unlock mbox channel */
            mbox_reg_writel(STAT_REG + (idx << SLOT_OFFSET), 0);
        }
    }while(0);

    /* err irq */
    if (val & 0xe) {
        mbox_reg_writel(IRQ_CLR, 0xe);// clear err irq
        if (val & 0x2) {
            idx = (val >> 16) & 0x7f;
            if (idx > MBOX_CHANNEL_NUM) {
                if (err_irq_callback) {
                    err_irq_callback(idx, ERROR_STATUS);
                }
            }
        }
        if (val & 0x8) {
            if (err_irq_callback) {
                err_irq_callback(-1, ERROR_STATUS);
            }
        }

        if (val & 0x4) {
            if (err_irq_callback) {
                err_irq_callback(-1, ERROR_STATUS);
            }
        }
    }
}
/*================================================================================================*/
/**
* @brief          Ipc mailbox hardware initial function
* @details        this function use to open clock and release clock of mailbox.
* @param[in]      void;
*
* @retval         void;
*
* @pre
* @post
*
* @implements
* @api
*
*/
void IpcMboxInit(void) {
    uint32 val = 0;
    val = REG_READ32(sys_common_addr + MBOX_RST_OFFSET);
    val &= ~BIT(MBOX_RST_BIT);
    REG_WRITE32(sys_common_addr + MBOX_RST_OFFSET, val);

    val = REG_READ32(sys_common_addr + MBOX_CLK_OFFSET);
    val |= BIT(MBOX_CLK_EB_BIT);
    REG_WRITE32(sys_common_addr + MBOX_CLK_OFFSET, val);

}
/*================================================================================================*/
/**
* @brief          mailbox data send function
* @details        this function will transfer data to remote processor
* @param[in]      channel_idx: mailbox slot index number.
* @param[in]      len: send data length, should be Multiple of 4, maximum number is 32.
* @param[in]      dst: remote destination addrress
* @param[in]      data : send data buffer pointer.
*
* @retval         void;
*
* @pre
* @post
*
* @implements
* @api
*
*/
int IpcMboxSendDataToOut(uint32 channel_idx, uint32 len, uint32 dst, uint32* data) {
    int ret;
    int master_id = -1;

    if(channel_idx > MBOX_CHANNEL_NUM){
        return MBOX_ERROR;
    }

    if((len % 4 != 0) || (len > MBOX_MAX_LEN)){
        return MBOX_ERROR;
    }

    if(dst > MBOX_MASTERID_MAX){
        return MBOX_ERROR;
    }

    ret = mbox_channel_has_lock(channel_idx, 1000, &master_id);
    if (!ret) {
        return MBOX_ERROR;
    }

    mbox_send_data(channel_idx, len, data);
    mbox_irq_trigger(channel_idx, len, dst);
    return MBOX_NO_ERROR;
}

#ifdef __cplusplus
}
#endif
