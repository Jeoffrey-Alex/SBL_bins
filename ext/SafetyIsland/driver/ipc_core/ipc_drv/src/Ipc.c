
#ifdef __cplusplus
extern "C" {
#endif
/*==================================================================================================
*                                        INCLUDE FILES
* 1) system and project includes
* 2) needed interfaces from external units
* 3) internal and external interfaces from this unit
==================================================================================================*/

#include "hwmailbox.h"
#include "Ipc.h"
#include "Ipc_rb.h"
#include "printf.h"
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
struct axera_msg_head {
	uint8 ver;
	uint8 size; /* byte */
	uint8 reserved[2];
};
/*==================================================================================================
*                                       LOCAL MACROS
==================================================================================================*/

/*==================================================================================================
*                                      LOCAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      LOCAL VARIABLES
==================================================================================================*/

static struct IpcRpmsgDevType* gRpmsgDev = NULL_PTR;
static struct IpcEptType* gEptDev = NULL_PTR;
static sint32 gIpcAllLinkStatus = LINK_DOWN;
static uint32 gIpcLinkCheckTimeoutS = 0;

/*==================================================================================================
*                                      GLOBAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/

/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/
static inline struct IpcEptType* IpcGetEndpointByIdx(int idx)
{
    int i;
    struct IpcEptType* pEpt = NULL_PTR;
    if (!gEptDev) {
        return pEpt;
    }
    for(i = 0; i < MaxEptNumber; i++){
        if((gEptDev + i)->UniqueId == idx){
            pEpt = gEptDev + i;
            break;
        }
    }

    return pEpt;
}

/* mailbox irq callback */
static int IpcRpmsgMboxIrq(int slot, uint32* data, uint32 len)
{
    uint32 vector_id = 0;
    //vector_id = data[1];
    vector_id = 1; /* mailbox irq with none data */
    platfrom_generate_sw_mbox_handler(vector_id);
    return 0;
}

/* register mailbox irq callback */
static inline void IpcHwinit(struct IpcRpmsgDevType* p_rp)
{
    int i;
    IpcMboxInit();
    for (i = 0; i < ChanMaxIndex; i++) {
        IpcMboxIrqRegister((p_rp + i)->MboxTx, IpcRpmsgMboxIrq);
        IpcMboxIrqRegister((p_rp + i)->MboxRx, IpcRpmsgMboxIrq);
    }
}

static inline int IpcGetSlotByLinkid(uint32 linkid)
{
    int i;
    int slot = -1;
    if(!gRpmsgDev){
        return -1;
    }
    for(i = 0; i < ChanMaxIndex; i++){
        if((uint32)gRpmsgDev[i].LinkId == linkid){
            slot = gRpmsgDev[i].MboxTx;
            break;
        }
    }

    return slot;
}

static inline int IpcGetRemoteAddrByLinkid(uint32 u32LinkId)
{
    int i;
    int s32RemoteAddr = -1;
    if(!gRpmsgDev){
        return -1;
    }

    for (i =0; i < ChanMaxIndex; i++) {
        if((uint32)gRpmsgDev[i].LinkId == u32LinkId){
            s32RemoteAddr = gRpmsgDev[i].RemoteCore;
            break;
        }
    }

    return s32RemoteAddr;
}

static inline int IpcSlotIdxXlate(uint32 U32VectorId)
{
    int s32LinkId;
    int s32Slot = -1;

    s32LinkId = RL_GET_LINK_ID(U32VectorId);
    s32Slot = IpcGetSlotByLinkid(s32LinkId);

    return s32Slot;
}

static inline int IpcGetDstIdxByCore(int core_id)
{
    int dst_id = -1;
    switch (core_id) {
        case KERNEL_ACORE:
            dst_id = ACORE_KERNEL_ADDR;
            break;
        case R_CORE0:
            dst_id = RCORE0_ADDR;
            break;
        case R_CORE1:
            dst_id = RCORE1_ADDR;
            break;
        default:
            return -1;
    }

    return dst_id;
}

static inline int IpcDstIdxXlate(uint32 vector_id)
{
    int link_id;
    int remote_core;
    int dst = -1;

    link_id = RL_GET_LINK_ID(vector_id);

    remote_core = IpcGetRemoteAddrByLinkid(link_id);
    dst = IpcGetDstIdxByCore(remote_core);

    return dst;
}

/* rpmsg lite init */
static inline int IpcChannelInit(struct IpcRpmsgDevType* p_rp)
{
    int i;
    int s32LinkId = -1;
    uint64 u64PhyAddr = 0;

    for (i = 0; i < ChanMaxIndex; i++) {
        u64PhyAddr = (p_rp + i)->PhyAddr;
        s32LinkId = (p_rp + i)->LinkId;

        if (p_rp->ChannelType == MASTER_CHAN) {
            (p_rp + i)->pInst = (void*)rpmsg_lite_master_init(env_map_patova(u64PhyAddr), SHMEM_SIZE, s32LinkId,
                            RL_NO_FLAGS, &(p_rp + i)->InstContext);
        } else {
            (p_rp + i)->pInst = (void*)rpmsg_lite_remote_init(env_map_patova(u64PhyAddr), s32LinkId,
                            RL_NO_FLAGS, &(p_rp + i)->InstContext);
        }

        if (!(p_rp + i)->pInst) {
            return CDD_IPC_NOT_OK;
        }
    }

    return CDD_IPC_OK;
}

static inline struct IpcRpmsgDevType* IpcFindRpmsgInstance(struct IpcRpmsgDevType* p_rp, uint32 u32LinkId)
{
    int i;

    for (i = 0; i < ChanMaxIndex; i++) {
        if ((uint32)(p_rp + i)->LinkId == u32LinkId) {
            return (p_rp + i);
        }
    }

    return NULL_PTR;
}

static int32_t IpcRpmsgCallback(void *payload, uint32_t payload_len, uint32_t src, void *priv)
{
    int ret;
    struct IpcEptType* pept = ((struct IpcEptType*)priv);

    if(payload_len > RL_BUFFER_PAYLOAD_SIZE){
        //todo list: call a error callback func
        goto end;
    }

    /*
        the following process is very important,
        need ns inform's endpoint can't get destination addr by static method, thus
        remote endpoint should send own addr to these endpoints
    */
    if (pept->RemoteAddr == (uint32)RL_ADDR_ANY) {
        pept->RemoteAddr = src;
    } else {
        if (pept->RemoteAddr != src) {
            goto end;
        }
    }

    //user has registered user rx buffer
    if (pept->RsvProcess.RxEnable == RX_ENABLE) {
        if (pept->ipc_cb) {
			/* trigger user's callback */
            ret = pept->ipc_cb(pept, (char*)payload, payload_len, src);
            if (IPC_PKG_HANDLE == ret) {
                goto end;
            }
        }
		/* copy data to static buffer */
        ret = ipc_circular_buf_put(&pept->RsvProcess.IpcRb,  payload, payload_len);
        if ((ret < 0) || (ret <= (int)payload_len)) {
            //todo list: call a error callback func
        }
    }

end:
    return RL_RELEASE;
}

static int32_t IpcRpmsgCheckEptCfg(void)
{
	int i, j;
	for (i = 0; i < MaxEptNumber; i++) {
		/* check self */
		if ((gEptDev + i)->RemoteAddr == RL_ADDR_ANY) {		/* NEED NS */
			if ((gEptDev + i)->LocalAddr == RL_ADDR_ANY) {
				if ((gEptDev + i)->NeedInform != NEED_NS) {
					printf("%s[%d] ept-%d check failed: must need NEED_NS when RL_ADDR_ANY used\n", __func__, __LINE__, i);
					return -1;
				} else {
					if (!(gEptDev + i)->EptName) {
						printf("%s[%d] ept-%d check failed: must need EPTNAME when NEED_NS used\n", __func__, __LINE__, i);
						return -1;
					}
				}
				continue;
			} else {
				printf("%s[%d] ept-%d check failed: all TX and RX must be set as RL_ADDR_ANY\n", __func__, __LINE__, i);
				return -1;
			}
		}

		/* static config */
		if (((gEptDev + i)->RemoteAddr >= 1024) || ((gEptDev + i)->LocalAddr >= 1024)) {
			printf("%s[%d] ept-%d check failed: static addr must less than 1024\n", __func__, __LINE__, i);
			return -1;
		}
		if ((gEptDev + i)->NeedInform == NEED_NS) {
			printf("%s[%d] ept-%d check failed: can not used NEED_NS when static configure\n", __func__, __LINE__, i);
			return -1;
		}
		if ((gEptDev + i)->RemoteAddr == (gEptDev + i)->LocalAddr) {
			printf("%s[%d] ept-%d check failed: TX/RX's addr can't be the same\n", __func__, __LINE__, i);
			return -1;
		}

		/* check with other, which bind the same PHY channel */
		for (j = i + 1; j < MaxEptNumber; j++) {
			if ((gEptDev + i)->LinkId != (gEptDev + j)->LinkId) {
				continue;
			}
			if ((gEptDev + j)->RemoteAddr != RL_ADDR_ANY) {
				if (((gEptDev + i)->RemoteAddr == (gEptDev + j)->LocalAddr) ||
						((gEptDev + i)->RemoteAddr == (gEptDev + j)->RemoteAddr)) {
					printf("%s[%d] ept-%d check with ept-%d failed: addr of any two EPT can't be the same\n", __func__, __LINE__, i, j);
					return -1;
				}
				if (((gEptDev + i)->LocalAddr == (gEptDev + j)->LocalAddr) ||
						((gEptDev + i)->LocalAddr == (gEptDev + j)->RemoteAddr)) {
					printf("%s[%d] ept-%d check with ept-%d failed: addr of any two EPT can't be the same\n", __func__, __LINE__, i, j);
					return -1;
				}
			}
		}
	}
	return 0;
}

static inline int IpcEptLinkUpCheck(int s32EptIdx)
{
    int ret;
    struct IpcEptType* p_dev;
    p_dev = IpcGetEndpointByIdx(s32EptIdx);
    if(!p_dev){
        return LINK_ERROR;
    }

	ret = rpmsg_lite_is_link_up(p_dev->pInst);
	if(ret == RL_TRUE){
		return LINK_UP;
	}else{
		return LINK_DOWN;
	}
}

static inline int IpcNsProcess(int s32EptIdx)
{
    int ret;
    struct IpcEptType* p_dev;
    p_dev = IpcGetEndpointByIdx(s32EptIdx);
    if(!p_dev){
        return CDD_IPC_NOT_OK;
    }

	if (p_dev->EptLinkStatus == LINK_DOWN) {
		if (LINK_UP != IpcEptLinkUpCheck(s32EptIdx)) {
			return CDD_IPC_NOT_OK;
		}

		if (p_dev->NeedInform != NEED_NS) {
			p_dev->EptLinkStatus = LINK_UP;
			return CDD_IPC_OK;
		}

		ret = rpmsg_ns_announce(p_dev->pInst, p_dev->pEpt, p_dev->EptName, RL_NS_CREATE);
		if (ret != RL_SUCCESS) {
			return CDD_IPC_NOT_OK;
		}

		p_dev->EptLinkStatus = LINK_UP;
	}
	return CDD_IPC_OK;
}


void SchM_Enter_IPC_EXCLUSIVE_AREA_0(void) {}
void SchM_Exit_IPC_EXCLUSIVE_AREA_0(void) {}


/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/

/*================================================================================================*/
/**
* @brief          trigger mailbox to inform remote core by vqueue id, used by rpmsg self
* @details        this function will ask mailbox to inform remote core by vqueue id
*
* @param[in]      vector_id: vqueue index
*
* @retval         CDD_IPC_NOT_OK
* @retval         CDD_IPC_OK
*
* @pre
* @post
*
* @implements
* @api
*
*/
int IpcRpmsgMboxInform(uint32 vector_id)
{
    int ret;
    sint32 slot_idx;
    sint32 dst;
    uint32 data[2] = {0};
    int len = 8;
    struct axera_msg_head head = {0};

    head.size = len;
    env_memcpy((void*)&data[0], (void*)&head, sizeof(struct axera_msg_head));

    data[1] = vector_id;
    slot_idx = IpcSlotIdxXlate(vector_id);
    dst = IpcDstIdxXlate(vector_id);
    if ((slot_idx < 0) || (dst < 0)) {
        return CDD_IPC_NOT_OK;
    }

    ret = IpcMboxSendDataToOut(slot_idx, len, dst, data);
    if (ret != MBOX_NO_ERROR) {
        return CDD_IPC_NOT_OK;
    }

    return CDD_IPC_OK;
}

/*================================================================================================*/
/**
* @brief          IPC driver initial process
* @details        this function will initial IPC function
*
* @param[in]      p_rp: rpmsg phy channel device pointer
* @param[in]      p_dev: endpoint device pointer
*
* @retval         CDD_IPC_NOT_OK
* @retval         CDD_IPC_OK
*
* @pre
* @post
*
* @implements
* @api
*
*/
int IpcInitial(struct IpcRpmsgDevType* p_rp, struct IpcEptType* p_dev)
{
    int i;
    int ret;
    struct rpmsg_lite_instance* pInst = NULL_PTR;
    struct rpmsg_lite_endpoint* pEpt = NULL_PTR;
    struct IpcRpmsgDevType* pRpdev = NULL_PTR;

    if((!p_rp) || (!p_dev)){
        goto end;
    }

    if (MaxEptNumber > EPT_UPPER_LIMIT) {
        goto end;
    }

	/* Init static global one time only */
	if (gRpmsgDev == NULL_PTR) {
		gEptDev = p_dev;
		gRpmsgDev = p_rp;
	} else {
		return 0;
	}
	if (0 != IpcRpmsgCheckEptCfg()) {
		printf("IpcRpmsgCheckEptCfg ept cfg check failed!\n");
		return -1;
	}

	/* register mailbox irq callback */
    IpcHwinit(gRpmsgDev);

	/* rpmsg lite init master or remote */
    ret = IpcChannelInit(gRpmsgDev);
    if (ret != CDD_IPC_OK) {
        goto end;
    }


    for (i = 0; i < MaxEptNumber; i++) {
		/* check on which rpmsg phy channel is used by ept device
		 * and Init the ept needed only */
        pRpdev = IpcFindRpmsgInstance(gRpmsgDev, (gEptDev + i)->LinkId);
        if (!pRpdev) {
            goto end;
        }

        pInst = pRpdev->pInst;

        pEpt = rpmsg_lite_create_ept(pInst, (gEptDev + i)->LocalAddr, IpcRpmsgCallback, (void*)(gEptDev + i), &(gEptDev + i)->EptContext);
        if (!pEpt) {
            goto end;
        }

        (gEptDev + i)->pInst = pInst;
        (gEptDev + i)->pEpt = pEpt;

        if ((gEptDev + i)->LocalAddr == RL_ADDR_ANY) {
			/* save the addr which is created auto by rpmsg */
            (gEptDev + i)->LocalAddr = pEpt->addr;
        }

		/* config static buffer which is define in ipc_cfg.c */
        ret = ipc_circular_buf_init(&(gEptDev + i)->RsvProcess.IpcRb, (gEptDev + i)->RbBuffer, WHOLE_RB_SIZE);
        if (ret < 0) {
            goto end;
        }
        (gEptDev + i)->EptLinkStatus = LINK_DOWN;
    }

    return CDD_IPC_OK;

end:
    gEptDev = NULL_PTR;
    gRpmsgDev = NULL_PTR;
    return CDD_IPC_NOT_OK;
}

/*================================================================================================*/
/**
* @brief          register receive data handle callback function
* @details        this function register a callback function to handle mreceive msg
*
* @param[in]      ept_idx: rpmsg channel device pointer
* @param[in]      cb_func: register callback function struction
*
*
* @retval         CDD_IPC_NOT_OK
* @retval         CDD_IPC_OK
*
* @implements
* @api
*
*/
int IpcEndpointCbRegister(int ept_idx, ipc_receive_cb cb_func)
{
    struct IpcEptType* p_dev = NULL;

    p_dev = IpcGetEndpointByIdx(ept_idx);
    if(!p_dev){
        return CDD_IPC_NOT_OK;
    }

    p_dev->ipc_cb = cb_func;

    return CDD_IPC_OK;
}

/*================================================================================================*/
/**
* @brief          unregister receive data handle callback function
* @details        this function unregister callback function to handle mreceive msg
*
* @param[in]      ept_idx: rpmsg channel device pointer
*
*
* @retval         CDD_IPC_NOT_OK
* @retval         CDD_IPC_OK
*
* @implements
* @api
*
*/
int IpcEndpointCbUnRegister(int ept_idx)
{
    struct IpcEptType* p_dev = NULL;

    p_dev = IpcGetEndpointByIdx(ept_idx);
    if(!p_dev){
        return CDD_IPC_NOT_OK;
    }

    p_dev->ipc_cb = NULL;

    return CDD_IPC_OK;
}

/*================================================================================================*/
/**
* @brief          IPC driver send data api
* @details        this function will send data to destination core
*
* @param[in]      ept_idx: the endpoint device unique ID
* @param[in]      data: the pointer of send data buffer
* @param[in]      len: send data size
*
* @retval         CDD_IPC_NOT_OK : Error state request has been accepted.
* @retval         CDD_IPC_OK : Error state request has not been accepted.
*
* @pre            use api function (IpcEptLinkUpCheck) to check endpoint link status
* @post
*
* @implements
* @api
*
*/
int IpcSendData(int ept_idx, void* data, uint32 len)
{
    int ret;
    struct IpcEptType* p_dev = NULL_PTR;

    p_dev = IpcGetEndpointByIdx(ept_idx);
    if(!p_dev){
        return CDD_IPC_NOT_OK;
    }

	if (p_dev->EptLinkStatus == LINK_DOWN) {
		return CDD_IPC_NOT_READY;
	}
    //ept should get remote addr by static cfg or name service inform method
    if (p_dev->RemoteAddr == RL_ADDR_ANY) {
        return CDD_IPC_NOT_OK;
    }

    ret = rpmsg_lite_send(p_dev->pInst, p_dev->pEpt, p_dev->RemoteAddr,
                                    data, len, 10000U);
    if (ret != RL_SUCCESS) {
        return CDD_IPC_NOT_OK;
    }

    return CDD_IPC_OK;
}

/*================================================================================================*/
/**
* @brief          Check endpoint's rpmsg channel's status
* @details        before we use endpoint to transfer data, we should use this function to
*                   check status of our endpoint
*
* @param[in]      s32EptIdx: the endpoint's unique id
*
* @retval         LINK_DOWN or LINK_UP or LINK_BUSY or LINK_IDLE.
*
* @pre
* @post
*
* @implements
* @api
*
*/
int IpcEptLinkStatusCheck(int s32EptIdx)
{
    struct IpcEptType* p_dev;
    p_dev = IpcGetEndpointByIdx(s32EptIdx);
    if(!p_dev){
        return LINK_ERROR;
    }

    return p_dev->EptLinkStatus;
}

/*================================================================================================*/
/**
* @brief          Enable Endpoint's receive function
* @details        Before we receive data, we should use this api to enable receive function
*
*
* @param[in]      s32EptIdx: the Endpoint's unique id
*
* @retval         CDD_IPC_NOT_OK : Error state request has been accepted.
* @retval         CDD_IPC_OK : Error state request has not been accepted.
*
* @pre            use api function (IpcEptLinkUpCheck) to check Endpoint link status
* @post           use api IpcReadData to receive data
*
* @implements
* @api
*
*/
int IpcOpenRxProcess(int s32EptIdx)
{
    struct IpcEptType* p_dev;
    p_dev = IpcGetEndpointByIdx(s32EptIdx);
    if (!p_dev) {
        return CDD_IPC_NOT_OK;
    }
    SchM_Enter_IPC_EXCLUSIVE_AREA_0();
    p_dev->RsvProcess.RxEnable = RX_ENABLE;
    SchM_Exit_IPC_EXCLUSIVE_AREA_0();
    return CDD_IPC_OK;
}
/*================================================================================================*/
/**
* @brief          Disable Endpoint's receive function
* @details        When the Endpoint don't need to receive data, please use this api to close receive process,
*                 otherwise, cpu loading will be wasted
*
* @param[in]      s32EptIdx: the Endpoint's unique id
*
* @retval         CDD_IPC_NOT_OK : Error state request has been accepted.
* @retval         CDD_IPC_OK : Error state request has not been accepted.
*
* @pre            use api function (IpcOpenRxProcess) to enable endpoint receive data process
* @post
*
* @implements
* @api
*
*/
void IpcCloseRxProcess(int s32EptIdx)
{
    struct IpcEptType* p_dev;

    p_dev = IpcGetEndpointByIdx(s32EptIdx);
    if (!p_dev) {
        return;
    }
    SchM_Enter_IPC_EXCLUSIVE_AREA_0();
    p_dev->RsvProcess.RxEnable = RX_DISABLE;
    circular_buf_clear(&p_dev->RsvProcess.IpcRb);
    SchM_Exit_IPC_EXCLUSIVE_AREA_0();
}

/*================================================================================================*/
/**
* @brief          Ipc driver read data api
* @details        Use this api to get
*
* @param[in]      s32EptIndex: the endpoint's unique id
* @param[in]      ReadBuffer: recevie data buffer pointer, buffer length should be (128 - 16 = 112) bytes
*
* @retval         Read data size, the value is 0 mean don't get data.
*                 -1: the ReadBuffer's size is less than receive's data size
*                 -2: this endpoint's receive process close;
* @pre            use api (IpcOpenRxProcess) to enable endpoint receive data process
* @post           use api (IpcCloseRxProcess) to close receive process
*
* @implements
* @api
*
*/
int IpcReadData(int s32EptIdx, char* ReadBuffer, int buffer_len)
{
    int ret = 0;
    int GetDataSize = 0;
    struct IpcEptType* p_dev = NULL_PTR;

    p_dev = IpcGetEndpointByIdx(s32EptIdx);
    if (!p_dev) {
        return 0;
    }

    if (p_dev->EptLinkStatus == LINK_DOWN) {
        return CDD_IPC_NOT_READY;
    }

    if (p_dev->RsvProcess.RxEnable == RX_ENABLE) {
        ret = ipc_circular_buf_get(&p_dev->RsvProcess.IpcRb, ReadBuffer, buffer_len);
        if(ret < 0){
            return -1;
        }
        GetDataSize = ret;
    }else{
        GetDataSize = -2;
    }

    return GetDataSize;
}

/*================================================================================================*/
/**
* @brief          Check all channel's link status durring boot
* @details        Run this function in a periodic task after IpcInitial
*
* @param[in]      void
*
* @retval         void
*
* @pre            use api function (IpcInitial) to initial IPC
* @post
*
* @implements
* @api
*
*/
void IpcMainFunctionHandleAllLinkup(void)
{
	if (gIpcAllLinkStatus == LINK_DOWN) {
		uint8 i;
		uint8 u8ErrNum = 0U;
		for (i = 0; i < MaxEptNumber; i++) {
			if (CDD_IPC_OK != IpcNsProcess(i)) {
				u8ErrNum++;
			}
		}

		if (u8ErrNum == 0U) {
			gIpcAllLinkStatus = LINK_UP;
			printf("%s all channel is ready\n", __func__);
		}

		if(gIpcLinkCheckTimeoutS++ >= IPC_LINK_CHECK_TIMEOUTS) {
			printf("%s check timeout\n", __func__);
			gIpcAllLinkStatus = LINK_ERROR;
			for (i = 0; i < MaxEptNumber; i++) {
				if((gEptDev + i)->EptLinkStatus != LINK_UP) {
					printf("%s ept[%d] is LINK_DOWN\n", __func__, i);
				}
			}
		}
	}
}

#ifdef __cplusplus
}
#endif
