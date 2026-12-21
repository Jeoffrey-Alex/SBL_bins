#ifdef __cplusplus
extern "C" {
#endif
/*==================================================================================================
*                                        INCLUDE FILES
* 1) system and project includes
* 2) needed interfaces from external units
* 3) internal and external interfaces from this unit
==================================================================================================*/
#include "Ipc.h"
#include "Logtty.h"

#include "printf.h"
#include "ipc_bm_cfg.h"
#include "logtty_bm_cfg.h"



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
#define BEGIN_CMD				(0x1122)
#define END_CMD					(0x4455)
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

/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/
#ifdef PRODUCT_AUTOSAR
#define IPCLOG_START_SEC_CODE
#include "IpcLog_MemMap.h"
#endif

static int LogBufferIsAvail(void) {
    return IpcLogData.IsInitial;
}

static int IpcLogCmdHandle(uint32 cmd){
    int ret = 0;
    switch(cmd){
        case BEGIN_CMD:
            IpcLogData.ProcessFlag = LOG_ALLOW_TRANS;
            break;
        case END_CMD:
            IpcLogData.ProcessFlag = LOG_STOP_TRANS;
            break;
        default:
            ret = -1;
            break;
    }
    return ret;
}
static void IpcLogDataReceive(int s32EptIndex){
    int ret;
    uint32 ReadCommand = 0;

	if (LINK_DOWN == IpcEptLinkStatusCheck(s32EptIndex)) {
		return;	//CDD_IPC_NOT_READY;
	}

    while(1) {
        ret = IpcReadData((int)s32EptIndex, (void*)&ReadCommand,  sizeof(uint32));
        if (ret == (int)sizeof(int)) {
            IpcLogCmdHandle(ReadCommand);
        } else {
            return;
        }
    }
}
#ifdef PRODUCT_AUTOSAR
#define IPCLOG_STOP_SEC_CODE
#include "IpcLog_MemMap.h"
#endif
/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/
#ifdef PRODUCT_AUTOSAR
#define IPCLOG_START_SEC_CODE
#include "IpcLog_MemMap.h"
#endif
/*================================================================================================*/
/**
 * @brief          IPC log transfer initial function.
 * @details        This function use to initial ringbuffer of IPC log
 *
 * @param[in]      void
 *
 * @return         void
 * @api
 */
void IpcLogInitial(void) {
    int ret;

    //ret = RB_Init(&IpcLogData.RingBuf, (uint8*)&buffer[0], IpcLogData.LogSize);
    ret = RB_Init(&IpcLogData.RingBuf, (uint8*)IpcLogData.LogStartAddr, IpcLogData.LogSize);
    if (RING_BUFFER_SUCCESS != ret) {
        IpcLogData.IsInitial = LOG_BUFF_NOT_INIT;
        printf("fail to allocate ringbuffer space for log\n");
        return;
    }
    IpcLogData.IsInitial = LOG_BUFF_INIT;
}

/*================================================================================================*/
/**
 * @brief          Get SBL Log area's size
 * @details        This function use to get sbl log's size
 *
 * @param[in]      void
 *
 * @return         uint32 sbl log write size
 * @api
 */
uint32 IpcSblLogSizeGet(void) {
    uint32 current_log_size = 0;
    /* the first 4 byte space store write size */
    current_log_size = *(uint32*)IpcLogData.LogSblAddr;
    return current_log_size;
}

/*================================================================================================*/
/**
 * @brief          Get SBL Log area's byte msg
 * @details        This function use to get byte msg according to index
 *
 * @param[in]      index--the sequence that need read in sbl log
 *                 msg--return sbl byte msg by index
 *
 * @return         0-success, -1-fail
 * @api
 */
uint32 IpcSblLogMsgByteGet(int index, uint8* msg) {
    int whole_log_size = 0;
    int current_log_size = 0;
    whole_log_size = IpcLogData.SblLogSize;
    /* the first 4 byte space store write size */
    current_log_size = *(uint32*)IpcLogData.LogSblAddr;
    if((current_log_size > (whole_log_size - 4)) || (current_log_size < index)){
        return -1;
    }

    (*msg) = *(uint8*)(IpcLogData.LogSblAddr + sizeof(uint32) + index);

    return 0;
}

/*================================================================================================*/
/**
 * @brief          IPC log data by byte add function.
 * @details        This function use to add one byte log message to IPC log ringbuffer
 *
 * @param[in]      data: added message in byte format
 *
 * @return         RING_BUFFER_ERROR: add success
*                  RING_BUFFER_SUCCESS: add failure
 * @api
 */
uint8 IpcLogByteInput(uint8 data) {
    if ((LOG_BUFF_INIT != LogBufferIsAvail())) {
        return RING_BUFFER_ERROR;
    }
    return RB_Write_Byte(&IpcLogData.RingBuf, data);
}

/*================================================================================================*/
/**
 * @brief          IPC log data by byte delete function.
 * @details        This function use to del one byte log information from IPC log ringbuffer
 *
 * @param[in]      *data: point of deleted message in byte format
 *
 * @return         RING_BUFFER_ERROR: delete success
*                  RING_BUFFER_SUCCESS: delete failure
 * @api
 */
uint8 IpcLogByteOutput(uint8* data) {
    if (LOG_BUFF_INIT != LogBufferIsAvail()) {
        return RING_BUFFER_ERROR;
    }
    return RB_Read_Byte(&IpcLogData.RingBuf, data);
}

/*================================================================================================*/
/**
 * @brief          IPC log Transfer detect function.
 * @details        This function use to detect whether trasnfer to kernel
 *
 * @param[in]      s32EptIndex:endpoint index
 *
 * @return         1--allow transfer
 *                 0--stop transfer
 * @api
 */

int IpcLogAllowTrans(int s32EptIndex) {
    IpcLogDataReceive(s32EptIndex);
    if (IpcLogData.ProcessFlag == LOG_ALLOW_TRANS) {
        return 1;
    }
    return 0;
}


#ifdef __cplusplus
}
#endif