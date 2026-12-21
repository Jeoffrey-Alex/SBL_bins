#ifndef IPC_RB_H
#define IPC_RB_H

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
#include "ipc_bm_cfg.h"
#include "rpmsg_lite.h"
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


/*==================================================================================================
*                                STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/
typedef struct IpcRbConstruct {
    uint32 length;
    char DataBuffer[RL_BUFFER_PAYLOAD_SIZE];
}IpcRbElement;

typedef struct circular_buf_t {
    IpcRbElement* buffer;
    sint32 head;
    sint32 tail;
    sint32 capacity;
    boolean full;
}IpcCircleBuffer;

/*==================================================================================================
*                                GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/


/*==================================================================================================
*                                    FUNCTION PROTOTYPES
==================================================================================================*/
void circular_buf_clear(IpcCircleBuffer* rb);
boolean circular_buf_full(IpcCircleBuffer* rb);
sint32 circular_buf_capacity(IpcCircleBuffer* rb);
boolean circular_buf_empty(IpcCircleBuffer* rb);
sint32 ipc_circular_buf_init(IpcCircleBuffer* rb, sint8* buffer, sint32 buffer_size);
sint32 ipc_circular_buf_size(IpcCircleBuffer* rb);
sint32 ipc_circular_buf_put(IpcCircleBuffer* rb, char* data, sint32 data_length);
sint32 ipc_circular_buf_get(IpcCircleBuffer* rb, char * data, sint32 len);


#ifdef __cplusplus
}
#endif

#endif /* IPC_H */

