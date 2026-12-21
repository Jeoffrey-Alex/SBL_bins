#include "ipc_demo.h"
#include "ipc_bm_cfg.h"
#include "Ipc.h"
#include "printf.h"

#define USER_BUFFER_LEN     (112) //128 - 16 = 112
#define RINGBUFFER_SIZE     (5)
#define UNCB_TEST_EPT_NUM   (3)

#define IPC_MCU_IS_PRESIDER (1)

enum {
	LP_KERNEL_TEST = 0x5e,  /* loopback test for kernel */
	PERF_TEST  = 0x45,      /* test for performance */
	LP_MCAL_TEST = 0x3e,    /* loopback test for mcal */
};

struct time_spec{
    u64 sec;
    u32 nsec;
};

struct send_data{
    u32 header;
    u32 cmd;
    struct time_spec time;
    u16 payload_len;
    u16 msg_count;
    u32 crc_code;
};

int ipc_demo_loopback(int s32EptId)
{
    struct send_data* pdata;
    int len = RL_BUFFER_PAYLOAD_SIZE;
    char pBuffer[RL_BUFFER_PAYLOAD_SIZE] = {0};
    int ret = CDD_IPC_OK;
    int RxGetLen = 0;
    int print_flag = 1;
	ret = IpcEptLinkStatusCheck(s32EptId);
	if(LINK_UP != ret) {
		return CDD_IPC_NOT_READY;
	}

    RxGetLen = IpcReadData((int)s32EptId, pBuffer, len);
    if (RxGetLen > 0) {
        pdata = (struct send_data*) pBuffer;
        if (pdata->cmd == PERF_TEST) {
            print_flag = 0;
        }

        ret = IpcSendData(s32EptId, pBuffer, RxGetLen);
        if (ret == CDD_IPC_NOT_OK) {
            printf("Polling:endpoint[%d] senddata failure\n", s32EptId);
            return CDD_IPC_NOT_OK;
        } else {
            if(print_flag){
                printf("Polling:Endpoint[%d] loopback data success\n", s32EptId);
            }
        }
    }else if(RxGetLen < 0){
        printf("Polling:endpoint[%d] receive data error\n", s32EptId);
        ret = CDD_IPC_NOT_OK;
    }else{
        /* no data, nothing to do */
    }

    return ret;
}

void ipc_demo_process(void) {
    ipc_demo_loopback(SampleEpt_R0Kernel_Test_ID1);
}
