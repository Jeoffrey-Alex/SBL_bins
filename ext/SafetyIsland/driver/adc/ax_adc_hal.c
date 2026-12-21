//PRQA S 3200, 3332 EOF

#include "cmn.h"
#include "timer.h"
#include "printf.h"
#include "ax_adc_hw.h"
#include "ax_adc_hal.h"

#if (ADC_AXERA_STL == STD_ON)
#include "Adc_stl.h"
#endif

int ax_thermal_rpmsg_process(void)
{
	int RxGetLen = 0, ret = 0;
	struct thermal_virt_msg thermal_msg_buf;
	struct thermal_virt_msg *pBuffer = &thermal_msg_buf;
	int vref = 0;
#if (ADC_AXERA_STL == STD_ON)
	int diff_channel = 0, temp1 = 0;
#endif

	ret = IpcEptLinkStatusCheck((int)SampleEpt_THM_ID);
	if(LINK_DOWN == ret) {
		return CDD_IPC_NOT_READY;
	}

	RxGetLen = IpcReadData((int)SampleEpt_THM_ID, (char *)pBuffer, (int)sizeof(struct thermal_virt_msg));
	if (RxGetLen > 0) {
		if (RxGetLen != (int)sizeof(thermal_msg_buf)) {
			printf("thermal get rpmsg unmatched len, 0x%x\n", RxGetLen);
			return CDD_IPC_NOT_OK;
		}

		if(THM_DATA_GET == pBuffer->cmd) {
			pBuffer->state = ax_adc_monitor_mode_simple_get((u32)pBuffer->channel);
			if(pBuffer->state != -1) {
				vref = ax_adc_monitor_mode_simple_get(AX_THM_VREF_HW_CHN);
				pBuffer->temp = step2temp(pBuffer->state, vref);
#if (ADC_AXERA_STL == STD_ON)
				Adc_Temp_Stl_Diagnosis(pBuffer->temp);

				diff_channel = pBuffer->channel - 1;
				if(diff_channel < 0) {
					diff_channel = -diff_channel;
				}
				temp1 = (int)ax_adc_monitor_mode_simple_get((u32)diff_channel);
				vref = ax_adc_monitor_mode_simple_get(AX_THM_VREF_HW_CHN);
				Adc_Temp_Redundance_Check(pBuffer->temp, step2temp(temp1, vref));
#endif
			}
		}

		pBuffer->state = 0;
		ret = IpcSendData((int)SampleEpt_THM_ID, pBuffer, (uint32)RxGetLen);
		if(ret == CDD_IPC_NOT_OK){
			printf("endpoint[%d] senddata failure\n", SampleEpt_THM_ID);
			return CDD_IPC_NOT_OK;
		}
	}

	return 0;
}
