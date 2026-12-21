/**
*   @file    ReservedMemory_cfg.h
*   @implements ReservedMemory_cfg.h_Artifact
*
*   @version 1.0.0
*
*   @brief   Axera reserved memory configuration header.
*   @details This file is the axera reserved memory configuration header. This
*            file is not automatically generated, need to modify match user's project.
*            If user modifies this configuration file, please pay attention to another file with the same name in the MCAL.
*
*   @addtogroup ReservedMemory_CFG
*   @{
*/
/*=================================================================================================
*   Project              :
*   Platform             : M57
*   Peripheral           : RESV_MEM
*   Dependencies         : none
*
*
*   (c) Copyright (c) 2019-2025 Axera Semiconductor, Inc.
*       Copyright 2019-2025 AXERA.
*   All Rights Reserved.
=================================================================================================*/
/*=================================================================================================
=================================================================================================*/
#ifndef RESV_MEM_CFG_H
#define RESV_MEM_CFG_H

#ifdef __cplusplus
extern "C"{
#endif

/*=================================================================================================
*                                        INCLUDE FILES
* 1) system and project includes
* 2) needed interfaces from external units
* 3) internal and external interfaces from this unit
=================================================================================================*/

/*=================================================================================================
*                              SOURCE FILE VERSION INFORMATION
=================================================================================================*/

/*=================================================================================================
*                                     FILE VERSION CHECKS
=================================================================================================*/

/*==================================================================================================
*                                          CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      DEFINES AND MACROS
==================================================================================================*/
/* reserved memory of iram: 0x400000~0x40ffff
 * The configuration of reserved memory needs to be matched at all stages,
 * otherwise, the problem of memory trampling will occur.
 * NOTE: Spinlock of only-nand save at AX_RESV_MEM_ADDR_COMMON,
 *       SBL,MCAL,UBOOT and KERNAL need to be modified simultaneously when you want to modify it */
#define AX_RESV_MEM_ADDR_RPMSG0     		(0x400000) /* size: 0x2000 used for rpmsg0 */
#define AX_RESV_MEM_ADDR_RPMSG1     		(0x402000) /* size: 0x2000 used for rpmsg1 */
#define AX_RESV_MEM_ADDR_RESERVED     		(0x404000) /* size: 0x2000 reserved for rpmsg */
#define AX_RESV_MEM_ADDR_IPCZC0     		(0x406000) /* size: 0x8000 used for ipczc0 */
#define AX_RESV_MEM_ADDR_COMMON     		(0x40E000) /* size: 0x400 used for common */
#define AX_RESV_MEM_ADDR_MCAL_LOG     		(0x40E400) /* size: 0x1800 used for save log of MCAL */
#define AX_RESV_MEM_ADDR_SBL_LOG     		(0x40FC00) /* size: 0x400 used for save log of SBL */

#define AX_RESV_MEM_SIZE_MCAL_LOG     		(0x1800)
#define AX_RESV_MEM_SIZE_SBL_LOG     		(0x400)
#define AX_RESV_MEM_ADDR_RTOS_VERSION       (AX_RESV_MEM_ADDR_COMMON + 0x4) /* rtos version in reserved memory */
/*==================================================================================================
*                                             ENUMS
==================================================================================================*/

/*==================================================================================================
*                                STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/

/*==================================================================================================
*                                GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/

/*==================================================================================================
*                                    FUNCTION PROTOTYPES
==================================================================================================*/

#ifdef __cplusplus
}
#endif

#endif /* _RESV_MEM_CFG_H_ */
