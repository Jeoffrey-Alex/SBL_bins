#ifndef IPC_H
#define IPC_H

#ifdef __cplusplus
extern "C" {
#endif

/*=================================================================================================
*                                        INCLUDE FILES
* 1) system and project includes
* 2) needed interfaces from external units
* 3) internal and external interfaces from this unit
=================================================================================================*/
#include "ipc_bm_cfg.h"
#include "cmn.h"
#include "Ipc_rb.h"
#include "rpmsg_lite.h"
#include "rpmsg_ns.h"
#include "rpmsg_platform.h"
#include "hwmailbox.h"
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
#define SHMEM_SIZE          (0x2000)

#define CDD_IPC_OK          (0)
#define CDD_IPC_NOT_OK      (-1)
#define CDD_IPC_NOT_READY   (-2)

#define RB_BUFFER_NUM       (10)

#define SINGLE_RB_SIZE      (sizeof(IpcRbElement))
#define WHOLE_RB_SIZE       (SINGLE_RB_SIZE * RB_BUFFER_NUM)

/*==================================================================================================
*                                             ENUMS
==================================================================================================*/
enum{
    R_CORE0 = 0,
    R_CORE1,
    KERNEL_ACORE,
};

enum{
    MASTER_CHAN = 0,
    SLAVE_CHAN,
};

enum{
    NEED_NS = 0,
    NEED_NOT_NS,
};

enum{
    RX_IDLE = 0,
    RX_GET_DATA,
    RX_ERROR,
};

enum{
    RX_DISABLE = 0,
    RX_ENABLE,
};

enum{
    LINK_UP = 0,
    LINK_DOWN,
    LINK_ERROR,
    LINK_BYPASS,
    LINK_BUSY,
    LINK_IDLE,
};

enum{
    IPC_PKG_HANDLE = 0,
    IPC_PKG_NOT_HANDLE,
};

/*==================================================================================================
*                                STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/
struct IpcEptType;

/*return IPC_PKG_HANDLE or IPC_PKG_NOT_HANDLE*/
typedef int (*ipc_receive_cb)(struct IpcEptType* pept, char* pmsg, sint32 data_size, uint32 src_addr);

struct IpcRsvType {
    int RxEnable; /*< @brief Enable Endpoint's rx process */
    IpcCircleBuffer IpcRb;
};

struct IpcEptType {
    const int UniqueId; /*< @brief Unique ID for this endpoint device */
    const int LinkId; /*< @brief Identify transfer rpmsg channle LinkId */
    uint32 LocalAddr; /*< @brief this endpoint's address */
    uint32 RemoteAddr; /*< @brief remote endpoint's address */
    struct rpmsg_lite_instance* pInst; /*< @brief Rpmsg channel's pointer */
    struct rpmsg_lite_endpoint* pEpt; /*< @brief Endpoint device pointer */
    int NeedInform; /*< @brief identify whether this endpoint should send name serivce request to remote device */
    const char* EptName; /*< @brief Name service request's endpoint name */
    int EptLinkStatus; /*< @brief status of EPT */
    struct rpmsg_lite_ept_static_context EptContext; /*< @brief Endpoint's Context value */
    struct IpcRsvType RsvProcess; /*< @brief Endpoint's Receive data process */
    sint8 RbBuffer[WHOLE_RB_SIZE]; /*< @brief ringbuffer's buffer location */
    ipc_receive_cb ipc_cb; /*< @brief receive msg callback function */
};

struct IpcRpmsgDevType {
    const int LinkId; /*< @brief This rpmsg channle's Linkid */
    const int ChannelType; /*< @brief this rpmsg channle's type[master or slave] */
    const int LocalCore; /*< @brief Local communication core ID */
    const int RemoteCore; /*< @brief Remote communication core ID */
    const int MboxTx; /*< @brief TX mailbox slot index */
    const int MboxRx; /*< @brief RX mailbox slot index, actualy, this slot is useless */
    const uint64 PhyAddr; /*< @brief Rpmsg channel's shm start address */
    struct rpmsg_lite_instance* pInst; /*< @brief Rpmsg channle pointer  */
    struct rpmsg_lite_instance InstContext; /*< @brief Rpmsg channel's Context value */
};
/*==================================================================================================
*                                GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/

extern struct IpcRpmsgDevType InstList[ChanMaxIndex];
extern struct IpcEptType EptList[MaxEptNumber];

/*==================================================================================================
*                                    FUNCTION PROTOTYPES
==================================================================================================*/


extern int IpcRpmsgMboxInform(uint32 vector_id);
extern int IpcInitial(struct IpcRpmsgDevType* p_rp, struct IpcEptType* p_dev);
extern int IpcSendData(int ept_idx, void* data, uint32 len);
extern int IpcOpenRxProcess(int s32EptIdx);
extern void IpcCloseRxProcess(int s32EptIdx);
extern int IpcEptLinkStatusCheck(int s32EptIdx);
extern int IpcReadData(int s32EptIdx, char* ReadBuffer, int buffer_len);
extern int IpcEndpointCbRegister(int ept_idx, ipc_receive_cb cb_func);
extern int IpcEndpointCbUnRegister(int ept_idx);
extern void IpcMainFunctionHandleAllLinkup(void);


#ifdef __cplusplus
}
#endif

#endif /* IPC_H */