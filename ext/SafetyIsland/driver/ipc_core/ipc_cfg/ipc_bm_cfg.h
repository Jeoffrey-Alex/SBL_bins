#ifndef DRIVER_IPC_CFG_H
#define DRIVER_IPC_CFG_H

#define EPT_UPPER_LIMIT     		(20)
/* Timeout time = task period * IPC_LINK_CHECK_TIMEOUTS */
#define IPC_LINK_CHECK_TIMEOUTS 	(3000)

typedef enum {
    ChanRcore0ToKernel_0 = 0,
    ChanMaxIndex,
} IpcChannelIdx;

/* MaxEptNumber shouldn't large than 20, otherwise, ipc initial process will fail */
typedef enum {
    SampleEpt_R0Kernel_Test_ID1 = 0,	/* test for R0-Acore kernel space */
    SampleEpt_LOG_ID,
    SampleEpt_FCU_ID,
    SampleEpt_DIAG_ID,
    SampleEpt_THM_ID,
    MaxEptNumber,
} IpcEptIdx;

#endif
