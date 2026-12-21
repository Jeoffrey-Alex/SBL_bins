/**************************************************************************************************
 *
 * Copyright (c) 2019-2024 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#ifndef __AX_ADC_HAL_H__
#define __AX_ADC_HAL_H__
#include "ipc_bm_cfg.h"
#include "Ipc.h"

/**
 * @enum thermal_req_cmd
 * @brief Enumeration for thermal request commands.
 *
 * This enumeration defines the commands used for thermal management.
 *
 * @var THM_HANDSHAKE
 *      Command for initiating a handshake.
 * @var THM_DATA_GET
 *      Command for retrieving thermal data.
 */
enum thermal_req_cmd {
	THM_HANDSHAKE = 0,
	THM_DATA_GET,
};

/**
 * @struct thermal_virt_msg
 * @brief Structure for thermal virtual message.
 *
 * This structure defines the format of a thermal virtual message
 * used for communication between components.
 *
 */
struct thermal_virt_msg {
	u32 src;
	int channel;
	int temp;
	int state;
	enum thermal_req_cmd cmd;
};

#endif //__AX_ADC_HAL_H__
