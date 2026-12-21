#ifndef LOGTTY_H
#define LOGTTY_H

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
#include "RB.h"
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


/*==================================================================================================
*                                             ENUMS
==================================================================================================*/
enum{
    LOG_STOP_TRANS = 0,
    LOG_ALLOW_TRANS
};

enum{
    LOG_BUFF_NOT_INIT = 0,
    LOG_BUFF_INIT
};

/*==================================================================================================
*                                STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/
struct IpcLogInst {
    uint32 LogStartAddr; /*< @brief Log memory start address */
    uint32 LogSize; /*< @brief Log buffer size */
    uint8* SBLLogStartAddr; /*< @brief reserved SBL Log start address */
    uint32 SBLLogSize; /*< @brief reserved SBL Log buffer size */
    RB_DescType RingBuf;
    int IsInitial;
    int ProcessFlag;
    uint32 LogSblAddr;
    uint32 SblLogSize;
};

/*==================================================================================================
*                                GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/


/*==================================================================================================
*                                    FUNCTION PROTOTYPES
==================================================================================================*/

void IpcLogInitial(void);
uint8 IpcLogByteInput(uint8 data);
uint8 IpcLogByteOutput(uint8* data);
int IpcLogAllowTrans(int s32EptIndex);
uint32 IpcSblLogSizeGet(void);
uint32 IpcSblLogMsgByteGet(int index, uint8* msg);


#ifdef __cplusplus
}
#endif

#endif /* LOGTTY_H */