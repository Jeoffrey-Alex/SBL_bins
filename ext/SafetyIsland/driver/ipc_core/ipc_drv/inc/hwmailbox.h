#ifndef HWMAILBOX_H
#define HWMAILBOX_H

#ifdef __cplusplus
extern "C" {
#endif

/*=================================================================================================
*                                        INCLUDE FILES
* 1) system and project includes
* 2) needed interfaces from external units
* 3) internal and external interfaces from this unit
=================================================================================================*/
#include "cmn.h"

/*=================================================================================================
*                              SOURCE FILE VERSION INFORMATION
=================================================================================================*/

/*=================================================================================================
*                                     FILE VERSION CHECKS
=================================================================================================*/

/*==================================================================================================
*                                          CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      DEFINES AND MACROS
==================================================================================================*/


/* Error status values */
#define MBOX_NO_ERROR                   (0U)
#define MBOX_ERROR                      (1U)
#define MBOX_CHANNEL_NUM                (32)

/* The interrupt of the corresponding core of MALIBOX can be triggered only by using the corresponding ID.
 * 0/1/2: used for A-CORE
 * 3: used for MCU-R0
 * 4: used for MCU-R1 */
#define ACORE_KERNEL_ADDR               (0)
#define ACORE_RESERVED_ADDR1            (1)
#define ACORE_RESERVED_ADDR2            (2)
#define RCORE0_ADDR                     (3)
#define RCORE1_ADDR                     (4)

#define MBOX_CORE0_IRQ_NUM              (40)
#define MBOX_CORE1_IRQ_NUM              (41)



/*==================================================================================================
*                                             ENUMS
==================================================================================================*/


enum{
    SLOT0 = 0,
    SLOT1,
    SLOT2,
    SLOT3,
    SLOT4,
    SLOT5,
    SLOT6,
    SLOT7,
    SLOT8,
    SLOT9,
    SLOT10,
    SLOT11,
    SLOT12,
    SLOT13,
    SLOT14,
    SLOT15,
    SLOT16,
    SLOT17,
    SLOT18,
    SLOT19,
    SLOT20,
    SLOT21,
    SLOT22,
    SLOT23,
    SLOT24,
    SLOT25,
    SLOT26,
    SLOT27,
    SLOT28,
    SLOT29,
    SLOT30,
    SLOT31
};

enum{
    NORMAL_IRQ_SLOT_IDX_OUTRANGE,
    DONE_IRQ_SLOT_IDX_OUTRANGE,
    TRANSFER_SLOT_IDX_ILLEGAL,
    ENTER_IRQ_NO_IRQ_STATUS,
    DATA_LEN_OUTRANGE,
    ERROR_STATUS,
};

/*==================================================================================================
*                                STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/

/*==================================================================================================
*                                GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/

/*==================================================================================================
*                                    FUNCTION PROTOTYPES
==================================================================================================*/

extern void IpcMboxInit(void);
extern void IpcMboxHandler(void);
extern int IpcMboxSendDataToOut(uint32 channel_idx, uint32 len, uint32 dst, uint32* data);
extern int IpcMboxIrqRegister(int idx, int (*cb)(int mbox_slot, uint32* data, uint32 len));


#ifdef __cplusplus
}
#endif

#endif /* HWMAILBOX_H */


