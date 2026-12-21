/**************************************************************************************************
 *
 * Copyright (c) 2019-2024 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#include "cmn.h"
#include "hsm_drv.h"
#include "secure.h"
#include "secure_debug.h"
#include "board.h"
#include "printf.h"
#include "remap.h"

struct secure_debug_header {
    uint32_t magic;
    int32_t value;
    uint32_t status;
    uint32_t res;
};

#define SECURE_DEBUG_MAC_SIZE       32

int secure_debug_get_status(SECURE_DEBUG_DEV dev, SECURE_DEBUG_STATUS *status)
{
	uint32_t bond_reg, bond_mask, sec_reg;

	switch (dev)
	{
		case SECURE_DEBUG_DEV_USB:
			sec_reg = SAFETY_SEC_GLB_USB;
			bond_reg = BOND_OPT0;
			bond_mask = OPT0_USB_DISABLE_MASK;
			break;
		case SECURE_DEBUG_DEV_EMAC0:
			sec_reg = SAFETY_SEC_GLB_SAFETY_EMAC;
			bond_reg = BOND_OPT0;
			bond_mask = OPT0_EMAC0_DISABLE_MASK;
			break;
		case SECURE_DEBUG_DEV_EMAC1:
			sec_reg = SAFETY_SEC_GLB_MAIN_EMAC;
			bond_reg = BOND_OPT0;
			bond_mask = OPT0_EMAC1_DISABLE_MASK;
			break;
		case SECURE_DEBUG_DEV_UART0:
			sec_reg = SAFETY_SEC_GLB_UART0;
			bond_reg = BOND_OPT0;
			bond_mask = OPT0_UART0_DISABLE_MASK;
			break;
		case SECURE_DEBUG_DEV_UART1:
			sec_reg = SAFETY_SEC_GLB_UART1;
			bond_reg = BOND_OPT1;
			bond_mask = OPT1_UART1_DISABLE_MASK;
			break;
		case SECURE_DEBUG_DEV_CAN6:
			sec_reg = SAFETY_SEC_GLB_CAN6;
			bond_reg = BOND_OPT1;
			bond_mask = OPT1_CAN6_DISABLE_MASK;
			break;
		case SECURE_DEBUG_DEV_JTAG:
			sec_reg = SAFETY_SEC_GLB_JTAG;
			bond_reg = BOND_OPT0;
			bond_mask = OPT0_JTAG_DISABLE_MASK;
			break;
		default:
			return -1;
	}
	if (readl(sec_reg) || (readl(bond_reg) & bond_mask)) {
		*status = DEBUG_DISABLE;
	} else {
		*status = DEBUG_ENABLE;
	}

	return 0;
}

int secure_debug_set_status(SECURE_DEBUG_DEV dev, SECURE_DEBUG_STATUS status)
{
	uint32_t sec_reg;

	switch (dev)
	{
		case SECURE_DEBUG_DEV_USB:
			sec_reg = SAFETY_SEC_GLB_USB;
			break;
		case SECURE_DEBUG_DEV_EMAC0:
			sec_reg = SAFETY_SEC_GLB_SAFETY_EMAC;
			break;
		case SECURE_DEBUG_DEV_EMAC1:
			sec_reg = SAFETY_SEC_GLB_MAIN_EMAC;
			break;
		case SECURE_DEBUG_DEV_UART0:
			sec_reg = SAFETY_SEC_GLB_UART0;
			break;
		case SECURE_DEBUG_DEV_UART1:
			sec_reg = SAFETY_SEC_GLB_UART1;
			break;
		case SECURE_DEBUG_DEV_CAN6:
			sec_reg = SAFETY_SEC_GLB_CAN6;
			break;
		case SECURE_DEBUG_DEV_JTAG:
			sec_reg = SAFETY_SEC_GLB_JTAG;
			break;
		default:
			return -1;
	}
	debug("set reg:0x%x, value=%d\n", sec_reg, status == DEBUG_ENABLE? 0 : 1);
	if (status == DEBUG_DISABLE) {
		writel(1, sec_reg);
	} else {
		writel(0, sec_reg);
	}

	return 0;
}

static int aes_encrypt(u8 *src, u32 size, u8 *dst)
{
    u32 key_id = 0;
    int ret;

    ret = cipher_aes_key_derive((u8 *)aes_ecb_derive_associated_data, sizeof(aes_ecb_derive_associated_data), &key_id);
    if (ret != 0) {
        printf("cipher_aes_key_derive fail\n");
        return ret;
    }
    ret = cipher_aes_assetkey_encrypt(key_id, remap_virt_to_phy_boot((u32)src), remap_virt_to_phy_boot((u32)dst), size);
    if (ret != 0) {
        asset_delete(key_id);
        printf("cipher_aes_assetkey_encrypt fail\n");
        return ret;
    }
    asset_delete(key_id);

    return 0;
}

static int aes_decrypt(u8 *src, u32 size, u8 *dst)
{
    u32 key_id = 0;
    int ret;

    ret = cipher_aes_key_derive((u8 *)aes_ecb_derive_associated_data, sizeof(aes_ecb_derive_associated_data), &key_id);
    if (ret != 0) {
        printf("cipher_aes_key_derive fail\n");
        return ret;
    }
    ret = cipher_aes_assetkey_decrypt(key_id, remap_virt_to_phy_boot((u32)src), remap_virt_to_phy_boot((u32)dst), size);
    if (ret != 0) {
        asset_delete(key_id);
        printf("cipher_aes_assetkey_decrypt fail\n");
        return ret;
    }
    asset_delete(key_id);

    return 0;
}

static int hmac_generate(u8 *src, u32 size, u8 *mac)
{
    u32 key_id = 0;
    int ret;

    ret = cipher_hmac_key_derive((u8 *)hmac_derive_associated_data, sizeof(hmac_derive_associated_data), &key_id);
    if (ret != 0) {
        printf("cipher_hmac_key_derive fail\n");
        return ret;
    }
    ret = cipher_hmac_assetkey_sha256(key_id, remap_virt_to_phy_boot((u32)src), (char *)mac, size);
    if (ret != 0) {
        asset_delete(key_id);
        printf("cipher_hmac_assetkey_sha256 fail\n");
        return ret;
    }
    asset_delete(key_id);

    return 0;
}

int secure_debug_config(u8 *buf, uint32_t len, uint32_t *status)
{
	struct secure_debug_header header;
	u8 digest[SECURE_DEBUG_MAC_SIZE];
	int ret;

	ret = secure_init();
	if (ret) {
		printf("secure_init fail\n");
		return ret;
	}
	ret = aes_decrypt(buf, sizeof(header), (u8 *)&header);
	if (ret) {
		printf("secure debug header aes decrypt fail\n");
		return SECURE_DEBUG_CRYPTO_ERR;
	}
	if (SECURE_DEBUG_MAGIC != header.magic) {
		//printf("secure debug header magic error:0x%x\n", header.magic);
		return SECURE_DEBUG_VERIFY_ERR;
	}
	ret = hmac_generate((u8 *)&header, sizeof(header), digest);
	if (ret) {
		printf("secure debug header hmac fail\n");
		return SECURE_DEBUG_CRYPTO_ERR;
	}
	if (ax_memcmp(digest, buf + sizeof(header), SECURE_DEBUG_MAC_SIZE) != 0) {
		//printf("secure debug header hmac verify fail\n");
		return SECURE_DEBUG_VERIFY_ERR;
	}
	if (header.value == -1) {
		*status = header.status;
	} else if (header.value > 0) {
		*status = header.status;
		header.value--;
		ret = hmac_generate((u8 *)&header, sizeof(header), buf + sizeof(header));
		if (ret) {
			printf("secure debug header hmac fail\n");
			return SECURE_DEBUG_CRYPTO_ERR;
		}
		ret = aes_encrypt((u8 *)&header, sizeof(header), buf);
		if (ret) {
			printf("secure debug header aes decrypt fail\n");
			return SECURE_DEBUG_CRYPTO_ERR;
		}
	} else {
		*status = 0;
	}

	return ret;
}
