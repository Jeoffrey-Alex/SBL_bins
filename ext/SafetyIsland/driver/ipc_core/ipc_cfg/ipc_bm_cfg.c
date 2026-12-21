#include "ipc_bm_cfg.h"
#include "Ipc.h"

#define R0_KERNEL_TEST_EPT_NAME "axera_sample_rpmsg0"
#define DIAG_EPT_NAME           "axera,diag_rpmsg"
#define FCU_EPT_NAME            "axera,fcu_rpmsg"
#define THM_EPT_NAME            "axera,thermal_rpmsg"

struct IpcRpmsgDevType InstList[ChanMaxIndex] =
{
	/* rpmsg phy channel0 used for r0 <---> a-core */
    {
        .LinkId = ChanRcore0ToKernel_0,	/* rpmsg phy channel-0 */
        .ChannelType = SLAVE_CHAN,
        .LocalCore = R_CORE0,
        .RemoteCore = KERNEL_ACORE,
        .MboxTx = SLOT0,				/* which slot of mailbox is used */
        .MboxRx = SLOT1,
        .PhyAddr = 0x400000,			/* shared mem addr */
    },
};

/* user's rpmsg ept config */
struct IpcEptType EptList[MaxEptNumber] =
{
    {
        .UniqueId = SampleEpt_R0Kernel_Test_ID1,
        .LinkId = ChanRcore0ToKernel_0,
        .LocalAddr = RL_ADDR_ANY,
        .RemoteAddr = RL_ADDR_ANY,
        .NeedInform = NEED_NS,
        .EptName = R0_KERNEL_TEST_EPT_NAME,
        .RsvProcess = {
            .RxEnable = RX_ENABLE,
        },
    },
    {
        .UniqueId = SampleEpt_LOG_ID,
        .LinkId = ChanRcore0ToKernel_0,
        .LocalAddr = 0x100,
        .RemoteAddr = 0x110,
        .NeedInform = NEED_NOT_NS,
        .EptName = NULL,
        .RsvProcess = {
            .RxEnable = RX_ENABLE,
        },
    },
    {
        .UniqueId = SampleEpt_FCU_ID,
        .LinkId = ChanRcore0ToKernel_0,
        .LocalAddr = RL_ADDR_ANY,
        .RemoteAddr = RL_ADDR_ANY,
        .NeedInform = NEED_NS,
        .EptName = FCU_EPT_NAME,
        .RsvProcess = {
            .RxEnable = RX_ENABLE,
        },
    },
    {
        .UniqueId = SampleEpt_DIAG_ID,
        .LinkId = ChanRcore0ToKernel_0,
        .LocalAddr = RL_ADDR_ANY,
        .RemoteAddr = RL_ADDR_ANY,
        .NeedInform = NEED_NS,
        .EptName = DIAG_EPT_NAME,
        .RsvProcess = {
            .RxEnable = RX_ENABLE,
        },
    },
    {
        .UniqueId = SampleEpt_THM_ID,
        .LinkId = ChanRcore0ToKernel_0,
        .LocalAddr = RL_ADDR_ANY,
        .RemoteAddr = RL_ADDR_ANY,
        .NeedInform = NEED_NS,
        .EptName = THM_EPT_NAME,
        .RsvProcess = {
            .RxEnable = RX_ENABLE,
        },
    },
};




