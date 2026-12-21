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
* @file           RB.c
* @requirements   DET004
*/
#include "cmn.h"
#include "RB.h"
#define RB_DEBUG (STD_OFF)


/*==================================================================================================
*                                        LOCAL MACROS
==================================================================================================*/

/*==================================================================================================
*                                      FILE VERSION CHECKS
==================================================================================================*/

/*==================================================================================================
*                          LOCAL TYPEDEFS (STRUCTURES, UNIONS, ENUMS)
==================================================================================================*/

/*==================================================================================================
*                                       LOCAL CONSTANTS
==================================================================================================*/


/*==================================================================================================
*                                       LOCAL VARIABLES
==================================================================================================*/


/*==================================================================================================
*                                       GLOBAL CONSTANTS
==================================================================================================*/


/*==================================================================================================
*                                       GLOBAL VARIABLES
==================================================================================================*/


/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/


/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/
/* put all DET code into defined section */

/*==================================================================================================
*                                       GLOBAL FUNCTIONS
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
uint8 RB_Init(RB_DescType *rb_handle, uint8 *buffer_addr ,uint32 buffer_size)
{
    /* Buffer array space must be greater than 2 and less than the maximum value of the data type */
    if((buffer_size < 2U) || (buffer_size == 0xFFFFFFFFU))
        return (uint8)RING_BUFFER_ERROR; /* Initialization failed */
    rb_handle->u32Head = 0 ; /* Reset head pointer */
    rb_handle->u32Tail = 0 ; /* Reset tail pointer */
    rb_handle->u32Length = 0 ; /* Reset stored data length */
    rb_handle->pArray_addr = buffer_addr ; /* Buffer storage array base address */
    rb_handle->u32MaxLength = buffer_size ; /* Buffer maximum storage capacity */
    return (uint8)RING_BUFFER_SUCCESS ; /* Buffer initialization successful */
}

/**
* @brief         Delete the data of the specified length starting from the head pointer.
*
* @api
* @param[in]     rb_handle The handle of the buffer structure to be initialized.
* @param[in]     length Length to delete.
* @param[out]    RING_BUFFER_SUCCESS error was detected during the function execution.
*                RING_BUFFER_ERROR Development error was detected and the function failed.
*/
uint8 RB_Delete(RB_DescType *rb_handle, uint32 length)
{
    if(rb_handle->u32Length < length)
        return (uint8)RING_BUFFER_ERROR ;
    else
    {
        if((rb_handle->u32Head + length) >= rb_handle->u32MaxLength)
            rb_handle->u32Head = length - (rb_handle->u32MaxLength - rb_handle->u32Head);
        else
            rb_handle->u32Head += length ;
        rb_handle->u32Length -= length ;
        return (uint8)RING_BUFFER_SUCCESS ;
    }
}

/**
* @brief         Write a byte to the end of the buffer.
*
* @api
* @param[in]     rb_handle The handle of the buffer structure to be initialized.
* @param[in]     data Bytes to write.
* @param[out]    RING_BUFFER_SUCCESS error was detected during the function execution.
*                RING_BUFFER_ERROR Development error was detected and the function failed.
*/
uint8 RB_Write_Byte(RB_DescType *rb_handle, uint8 data)
{
    /* Buffer array is full, causing overwrite error */
    if(rb_handle->u32Length == (rb_handle->u32MaxLength)) {
        return (uint8)RING_BUFFER_ERROR ;
    } else {
        *(rb_handle->pArray_addr + rb_handle->u32Tail) = data;
        rb_handle->u32Length ++ ;
        rb_handle->u32Tail ++ ;
    }
    /* If the tail pointer exceeds the end of the array,
     the tail pointer points to the beginning of the buffer array, forming a loop */
    if(rb_handle->u32Tail > (rb_handle->u32MaxLength - 1U))
        rb_handle->u32Tail = 0U ;
    return (uint8)RING_BUFFER_SUCCESS ;
}

/**
* @brief         Read a byte from the buffer head pointer.
*
* @api
* @param[in]     rb_handle The handle of the buffer structure to be initialized.
* @param[in]     output_addr The address where the bytes read are stored.
* @param[out]    RING_BUFFER_SUCCESS error was detected during the function execution.
*                RING_BUFFER_ERROR Development error was detected and the function failed.
*/
uint8 RB_Read_Byte(RB_DescType *rb_handle, uint8 *output_addr)
{
    if (rb_handle->u32Length != 0U)/* Data not read out */
    {
        *output_addr = *(rb_handle->pArray_addr + rb_handle->u32Head);
        rb_handle->u32Head ++ ;
        rb_handle->u32Length -- ;
        /* If the head pointer exceeds the end of the array,
        the head pointer points to the beginning of the array, forming a loop */
        if(rb_handle->u32Head > (rb_handle->u32MaxLength - 1U))
            rb_handle->u32Head = 0U;
        return (uint8)RING_BUFFER_SUCCESS;
    }
    return (uint8)RING_BUFFER_ERROR ;
}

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
uint8 RB_Write_String(RB_DescType *rb_handle, uint8 *input_addr, uint32 write_length)
{
    /* If there is not enough storage space for new data, return error */
    if((rb_handle->u32Length + write_length) > (rb_handle->u32MaxLength)){
        return (uint8)RING_BUFFER_ERROR;
    } else {
        /* Set two write lengths */
        uint32 write_size_a, write_size_b;
        /* If the sequential available length is less than the write length,
        the data needs to be split into two writes */
        if((rb_handle->u32MaxLength - rb_handle->u32Tail) < write_length)
        {
            write_size_a = rb_handle->u32MaxLength - rb_handle->u32Tail ;/* Write from tail pointer to end of storage array */
            write_size_b = write_length - write_size_a ;/* Write from beginning of storage array */
            /* Copy a and b segments of data to storage array */
            memcpy(rb_handle->pArray_addr + rb_handle->u32Tail, input_addr, write_size_a);
            memcpy(rb_handle->pArray_addr, input_addr + write_size_a, write_size_b);
            rb_handle->u32Length += write_length ;/* Record how much new data is stored */
            rb_handle->u32Tail = write_size_b ;/* Reposition tail pointer */
        }
        else/* If the sequential available length is greater than or equal to the write length, only one write is needed */
        {
            write_size_a = write_length;/* Write from tail pointer to end of storage array */
            memcpy(rb_handle->pArray_addr + rb_handle->u32Tail, input_addr, write_size_a);
            rb_handle->u32Length += write_length;/* Record how much new data is stored */
            rb_handle->u32Tail += write_size_a;/* Reposition tail pointer */
            if(rb_handle->u32Tail == rb_handle->u32MaxLength)
                rb_handle->u32Tail = 0;/* If the tail pointer just wrote to the end of the array, go back to the beginning to prevent overflow */
        }
        return (uint8)RING_BUFFER_SUCCESS;
    }
}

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
uint8 RB_Read_String(RB_DescType *rb_handle, uint8 *output_addr, uint32 read_length)
{
    if(read_length > rb_handle->u32Length)
        return (uint8)RING_BUFFER_ERROR;
    else
    {
        uint32 Read_size_a, Read_size_b ;
        if(read_length > (rb_handle->u32MaxLength - rb_handle->u32Head))
        {
            Read_size_a = rb_handle->u32MaxLength - rb_handle->u32Head ;
            Read_size_b = read_length - Read_size_a ;
            memcpy(output_addr, rb_handle->pArray_addr + rb_handle->u32Head, Read_size_a);
            memcpy(output_addr + Read_size_a, rb_handle->pArray_addr, Read_size_b);
            rb_handle->u32Length -= read_length ;/* Record remaining data */
            rb_handle->u32Head = Read_size_b ;/* Reposition head pointer */
        }
        else
        {
            Read_size_a = read_length ;
            memcpy(output_addr, rb_handle->pArray_addr + rb_handle->u32Head, Read_size_a);
            rb_handle->u32Length -= read_length ;/* Record remaining data */
            rb_handle->u32Head += Read_size_a ;/* Reposition head pointer */
            if(rb_handle->u32Head == rb_handle->u32MaxLength)
                rb_handle->u32Head = 0 ;/* If the head pointer just wrote to the end of the array, go back to the beginning to prevent overflow */
        }
        return (uint8)RING_BUFFER_SUCCESS;
    }
}

/**
* @brief         Get the length of data stored in the buffer.
*
* @api
* @param[in]     rb_handle The handle of the buffer structure to be initialized.
* @param[out]    Returns the length of data stored in the buffer.
*/
uint32 RB_Get_Length(RB_DescType *rb_handle)
{
    return rb_handle->u32Length;
}

/**
* @brief         Get the available storage space in the buffer.
*
* @api
* @param[in]     rb_handle The handle of the buffer structure to be initialized.
* @param[out]    Returns the available storage space in the buffer.
*/
uint32 RB_Get_FreeSize(RB_DescType *rb_handle)
{
    return (rb_handle->u32MaxLength - rb_handle->u32Length);
}


#ifdef __cplusplus
}
#endif

/** @} */

