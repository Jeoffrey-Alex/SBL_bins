/**************************************************************************************************
 *
 * Copyright (c) 2019-2025 Axera Semiconductor Co., Ltd. All Rights Reserved.
 *
 * This source file is the property of Axera Semiconductor Co., Ltd. and
 * may not be copied or distributed in any isomorphic form without the prior
 * written consent of Axera Semiconductor Co., Ltd.
 *
 **************************************************************************************************/

#ifndef __FDL_USB_PORTME_H__
#define __FDL_USB_PORTME_H__

#ifdef PRODUCT_SBL
#include "cmn.h"
#include "printf.h"

#else
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long u64;

static inline void writel(u32 value, u8 *addr)
{
	*(volatile u32 *)addr = value;
}

static inline u32 readl(u8 *addr)
{
	return *(const volatile u32 *)addr;
}

#define NOOP(...)
#define debug    NOOP
#define info   NOOP
#define err    NOOP

#endif



#endif /* __FDL_USB_PORTME_H__ */
