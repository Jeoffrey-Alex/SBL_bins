#include "ipc_util.h"
#include "ipc_bm_cfg.h"
#include "Ipc.h"
#include "hwmailbox.h"
#include "printf.h"
#include "core.h"
#include "cmn.h"
#include "irqchip.h"

#define MBOX_CORE0_IRQ_NUM      (40)
#define MBOX_CORE1_IRQ_NUM      (41)

int ipc_initial(void) {
    int ret;
    int irq_num;
    if (GetCoreID()) {
        irq_num = MBOX_CORE1_IRQ_NUM;
    } else {
        irq_num = MBOX_CORE0_IRQ_NUM;
    }

    /* irq initial */
    request_irq(irq_num, IpcMboxHandler);
    enable_irq(irq_num);

	/* Init all rpmsg phy and ept which config in ipc_bm_cfg.c */
	ret = IpcInitial(InstList, EptList);
	if (ret != CDD_IPC_OK) {
		printf("\nipc channel initial failure\n");
        return -1;
	} else {
		printf("\nipc channel initial okay\n");
	}
    return 0;
}

void ipc_process(void) {
    IpcMainFunctionHandleAllLinkup();
}
