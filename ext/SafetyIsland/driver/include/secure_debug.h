/**************************************************************************************************
 *
 * Copyright (c) 2019-2024 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/
#ifndef _SECURE_DEBUG_H_
#define _SECURE_DEBUG_H_

typedef enum {
	SECURE_DEBUG_DEV_USB = 0,
	SECURE_DEBUG_DEV_EMAC0,
	SECURE_DEBUG_DEV_EMAC1,
	SECURE_DEBUG_DEV_UART0,
	SECURE_DEBUG_DEV_UART1,
	SECURE_DEBUG_DEV_CAN6,
	SECURE_DEBUG_DEV_JTAG,
	SECURE_DEBUG_DEV_MAX,
} SECURE_DEBUG_DEV;

typedef enum {
	DEBUG_DISABLE = 0,
	DEBUG_ENABLE = 1,
} SECURE_DEBUG_STATUS;

typedef enum {
	SECURE_DEBUG_CRYPTO_ERR = -1,
	SECURE_DEBUG_VERIFY_ERR = -2,
} SECURE_DEBUG_ERR;

#define SECURE_DEBUG_FILE_SIZE      0x30

#define SECURE_DEBUG_MAGIC          0x44455547

struct secure_debug_bootparams {
	uint32_t magic;
	uint32_t checksum;
	uint32_t status;
	uint32_t res;
	u8 file[SECURE_DEBUG_FILE_SIZE];
};

int secure_debug_get_status(SECURE_DEBUG_DEV dev, SECURE_DEBUG_STATUS *status);
int secure_debug_set_status(SECURE_DEBUG_DEV dev, SECURE_DEBUG_STATUS status);
int secure_debug_config(u8 *buf, uint32_t len, uint32_t *status);

#endif
