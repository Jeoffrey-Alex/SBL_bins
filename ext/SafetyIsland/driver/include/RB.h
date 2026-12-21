/**
* @file        RB.h
*
*/

/**
* @page misra_violations MISRA-C:2004 violations
*
* @section RB_h_REF_1
* Violates MISRA 2004 Required Rule 19.15, Repeated include file
* This comes from the order of includes in the .c file and from include dependencies. As a safe
* approach, any file must include all its dependencies. Header files are already protected against
* double inclusions.
*
* @section [global]
* Violates MISRA 2004 Required Rule 5.1, Identifiers (internal and external) shall not rely on the
* significance of more than 31 characters.The used compilers use more than 31 chars for
* identifiers.
*
* @section [global]
* Violates MISRA 2004 Required Rule 20.2, The names of standard library macros, objects and functions
* shall not be reused. The driver needs to use defines starting with letter E.
*/

#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#ifdef __cplusplus
extern "C"{
#endif

/*==================================================================================================
*                                         INCLUDE FILES
* 1) system and project includes
* 2) needed interfaces from external units
* 3) internal and external interfaces from this unit
==================================================================================================*/
/**
* @file        RB.h
* @brief Include platform types
* @violates @ref RB_h_REF_1 MISRA 2004 Required Rule 19.15, Repeated include file
*/
#include "cmn.h"


/*==================================================================================================
*                               SOURCE FILE VERSION INFORMATION
==================================================================================================*/

/*==================================================================================================
*                                      FILE VERSION CHECKS
==================================================================================================*/

/*==================================================================================================
*                                          CONSTANTS
==================================================================================================*/


/*==================================================================================================
*                                       DEFINES AND MACROS
==================================================================================================*/

#define RING_BUFFER_SUCCESS     0x01
#define RING_BUFFER_ERROR       0x00

/*==================================================================================================
*                                             ENUMS
==================================================================================================*/

/*==================================================================================================
*                                 STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/

/* Ring buffer structure */
typedef struct
{
    uint32 u32Head ;             /* Operate the head pointer */
    uint32 u32Tail ;             /*  Operation tail pointer */
    uint32 u32Length ;           /* Length of stored data */
    uint8 *pArray_addr ;         /* Buffer store array base address */
    uint32 u32MaxLength ;       /* Maximum amount of data that can be stored in the buffer */
} RB_DescType;

/*==================================================================================================
*                                 GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/


/*==================================================================================================
*                                     FUNCTION PROTOTYPES
==================================================================================================*/

/**
* @brief         Initialize a new buffer.
*
* @api
* @param[in]     rb_handle The handle of the buffer structure to be initialized.
* @param[in]     buffer_addr Externally defined buffer array, must be of type uint8
* @param[in]     buffer_size Externally defined buffer array space length
* @param[out]    RING_BUFFER_SUCCESS error was detected during the function execution.
*                RING_BUFFER_ERROR Development error was detected and the function failed.
*/
uint8 RB_Init(RB_DescType *rb_handle, uint8 *buffer_addr ,uint32 buffer_size);

/**
* @brief         Delete the data of the specified length starting from the head pointer.
*
* @api
* @param[in]     rb_handle The handle of the buffer structure to be initialized.
* @param[in]     length Length to delete.
* @param[out]    RING_BUFFER_SUCCESS error was detected during the function execution.
*                RING_BUFFER_ERROR Development error was detected and the function failed.
*/
uint8 RB_Delete(RB_DescType *rb_handle, uint32 length);

/**
* @brief         Write a byte to the end of the buffer.
*
* @api
* @param[in]     rb_handle The handle of the buffer structure to be initialized.
* @param[in]     data Bytes to write.
* @param[out]    RING_BUFFER_SUCCESS error was detected during the function execution.
*                RING_BUFFER_ERROR Development error was detected and the function failed.
*/
uint8 RB_Write_Byte(RB_DescType *rb_handle, uint8 data);

/**
* @brief         Write data of specified length to the end of the buffer.
*
* @api
* @param[in]     rb_handle The handle of the buffer structure to be initialized.
* @param[in]     input_addr The base address of the data to be written
* @param[in]     write_length The number of bytes to write
* @param[out]    RING_BUFFER_SUCCESS error was detected during the function execution.
*                RING_BUFFER_ERROR Development error was detected and the function failed.
*/
uint8 RB_Write_String(RB_DescType *rb_handle, uint8 *input_addr, uint32 write_length);

/**
* @brief         Read a byte from the buffer head pointer.
*
* @api
* @param[in]     rb_handle The handle of the buffer structure to be initialized.
* @param[in]     output_addr The address where the bytes read are stored.
* @param[out]    RING_BUFFER_SUCCESS error was detected during the function execution.
*                RING_BUFFER_ERROR Development error was detected and the function failed.
*/
uint8 RB_Read_Byte(RB_DescType *rb_handle, uint8 *output_addr);

/**
* @brief         Read data of specified length from the buffer header and save it to the specified address.
*
* @api
* @param[in]     rb_handle The handle of the buffer structure to be initialized.
* @param[in]     output_addr The address where the read data is saved.
* @param[in]     read_length The number of bytes to raad
* @param[out]    RING_BUFFER_SUCCESS error was detected during the function execution.
*                RING_BUFFER_ERROR Development error was detected and the function failed.
*/
uint8 RB_Read_String(RB_DescType *rb_handle, uint8 *output_addr, uint32 read_length);

/**
* @brief         Get the length of data stored in the buffer.
*
* @api
* @param[in]     rb_handle The handle of the buffer structure to be initialized.
* @param[out]    Returns the length of data stored in the buffer.
*/
uint32 RB_Get_Length(RB_DescType *rb_handle);

/**
* @brief         Get the available storage space in the buffer.
*
* @api
* @param[in]     rb_handle The handle of the buffer structure to be initialized.
* @param[out]    Returns the available storage space in the buffer.
*/
uint32 RB_Get_FreeSize(RB_DescType *rb_handle);


#ifdef __cplusplus
}
#endif

#endif /* #ifndef RING_BUFFER_H */

/** @} */
