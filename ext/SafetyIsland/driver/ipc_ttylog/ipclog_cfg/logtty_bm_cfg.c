#include "Logtty.h"
#include "logtty_bm_cfg.h"
#include "ReservedMemory_cfg.h"

struct IpcLogInst IpcLogData = {
    .LogStartAddr = AX_RESV_MEM_ADDR_MCAL_LOG, /* temp share memory address */
    .LogSize = AX_RESV_MEM_SIZE_MCAL_LOG,
    .ProcessFlag = LOG_STOP_TRANS,
    .IsInitial = LOG_BUFF_NOT_INIT,
    .RingBuf = {0},
    .LogSblAddr = AX_RESV_MEM_ADDR_SBL_LOG, /* sbl start address */
    .SblLogSize = AX_RESV_MEM_SIZE_SBL_LOG, /* sbl log buffer size */
};
