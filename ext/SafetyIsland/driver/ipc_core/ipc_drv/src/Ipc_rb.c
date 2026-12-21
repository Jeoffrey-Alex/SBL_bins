#ifdef __cplusplus
extern "C" {
#endif
/*==================================================================================================
*                                        INCLUDE FILES
* 1) system and project includes
* 2) needed interfaces from external units
* 3) internal and external interfaces from this unit
==================================================================================================*/
#include "Ipc_rb.h"
/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/

/*==================================================================================================
*                                     FILE VERSION CHECKS
==================================================================================================*/

/*==================================================================================================
*                                      GLOBAL VARIABLES
==================================================================================================*/

/*==================================================================================================
*                          LOCAL TYPEDEFS (STRUCTURES, UNIONS, ENUMS)
==================================================================================================*/

/*==================================================================================================
*                                       LOCAL MACROS
==================================================================================================*/

/*==================================================================================================
*                                      LOCAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      LOCAL VARIABLES
==================================================================================================*/

/*==================================================================================================
*                                      GLOBAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/

/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/

static int advance_pointer(IpcCircleBuffer* rb)
{
    int ret = 0;
    if (rb->full) {
        rb->tail = (rb->tail + 1) % rb->capacity;
        ret = -1;
    }

    rb->head = (rb->head + 1) % rb->capacity;
    rb->full = (rb->head == rb->tail);
    return ret;
}

static void retreat_pointer(IpcCircleBuffer* rb)
{
    rb->full = FALSE;
    rb->tail = (rb->tail + 1) % rb->capacity;
}

/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/

/*================================================================================================*/
/**
* @brief          clear ringbuffer
* @details        Use this api to clear ringbuffer
*
* @param[in]      rb: the pointer of ringbuffer
*
* @retval         void
* @pre            use api (ipc_circular_buf_init) to initial ringbuffer pointer
* @post           none
*
* @implements
* @api
*
*/
void circular_buf_clear(IpcCircleBuffer* rb){
    rb->full = FALSE;
    rb->head = 0;
    rb->tail = 0;
}

/*================================================================================================*/
/**
* @brief          check ringbuffer is full state
* @details        Use this api to get ringbuffer full state
*
* @param[in]      rb: the pointer of ringbuffer
*
* @retval         boolean(true ort false)
* @pre            use api (ipc_circular_buf_init) to initial ringbuffer pointer
* @post           none
*
* @implements
* @api
*
*/
boolean circular_buf_full(IpcCircleBuffer* rb)
{
    return rb->full;
}

/*================================================================================================*/
/**
* @brief          get ringbuffer's capacity
* @details        Use this api to get ringbuffer's capacity
*
* @param[in]      rb: the pointer of ringbuffer
*
* @retval         void
* @pre            use api (ipc_circular_buf_init) to initial ringbuffer pointer
* @post           none
*
* @implements
* @api
*
*/
sint32 circular_buf_capacity(IpcCircleBuffer* rb)
{
    return rb->capacity;
}

/*================================================================================================*/
/**
* @brief          check ringbuffer empty state
* @details        Use this api to check ringbuffer's empty state
*
* @param[in]      rb: the pointer of ringbuffer
*
* @retval         boolean (true or false)
* @pre            use api (ipc_circular_buf_init) to initial ringbuffer pointer
* @post           none
*
* @implements
* @api
*
*/
boolean circular_buf_empty(IpcCircleBuffer* rb)
{
    return (!rb->full && (rb->head == rb->tail));
}

/*================================================================================================*/
/**
* @brief          ringbuffer initial function
* @details        Use this api to initial a ringbuffer
*
* @param[in]      rb: the pointer of ringbuffer
* @param[in]      buffer: the pointer of ringbuffer
* @param[in]      buffer_size: the pointer of ringbuffer
*
* @retval         return zero present success, nonzero is failure
* @pre            none
* @post           none
*
* @implements
* @api
*
*/
sint32 ipc_circular_buf_init(IpcCircleBuffer* rb, sint8* buffer, sint32 buffer_size)
{
    sint32 element_size = 0;
    if (!rb) {
        return -1;
    }
    element_size = sizeof(IpcRbElement);

    if((buffer_size % element_size) != 0){
        return -2;
    }

    rb->capacity = buffer_size / element_size;
    rb->buffer = (IpcRbElement*)buffer;

    return 0;
}
/*================================================================================================*/
/**
* @brief          get ringbuffer current size
* @details        Use this api to get a ringbuffer's used size
*
* @param[in]      rb: the pointer of ringbuffer
* @param[in]      buffer: the pointer of ringbuffer
* @param[in]      buffer_size: the pointer of ringbuffer
*
* @retval         return rinbuffer's used size, nonzero present failure
* @pre            use api (ipc_circular_buf_init) to initial ringbuffer pointer
* @post           none
*
* @implements
* @api
*
*/
sint32 ipc_circular_buf_size(IpcCircleBuffer* rb)
{
    sint32 size = rb->capacity;

    if (!rb) {
        return -1;
    }

    if(FALSE == rb->full)
    {
        if(rb->head >= rb->tail)
        {
            size = (rb->head - rb->tail);
        }
        else
        {
            size = (rb->capacity + rb->head - rb->tail);
        }
    }

    return size;
}
/*================================================================================================*/
/**
* @brief          write data to ringbuffer
* @details        this function write data to a ringbuffer
*
* @param[in]      rb: the pointer of ringbuffer
* @param[in]      data: input to ringbuffer's data pointer
* @param[in]      data_length: data's length, this length shouldn't be large than rpmsg's payload size(RL_BUFFER_PAYLOAD_SIZE)
*
* @retval         return size of write to ringbuffer, -1 present input data is overlap
* @pre            use api (ipc_circular_buf_init) to initial ringbuffer pointer
* @post           none
*
* @implements
* @api
*
*/
sint32 ipc_circular_buf_put(IpcCircleBuffer* rb, char* data, sint32 data_length)
{
    int ret = 0;
    IpcRbElement* write_buffer;
    sint32 write_len = 0;
    write_len = data_length;
    if (data_length > (sint32)RL_BUFFER_PAYLOAD_SIZE) {
        write_len = RL_BUFFER_PAYLOAD_SIZE;
    }
    write_buffer = rb->buffer + rb->head;
    write_buffer->length = write_len;
    memcpy(write_buffer->DataBuffer, data, write_len);

    ret = advance_pointer(rb);
    if (ret < 0) {
        /* data is overlap */
        write_len = -1;
    }
    return write_len;
}
/*================================================================================================*/
/**
* @brief          read msg from ringbuffer
* @details        read data from a ringbuffer
*
* @param[in]      rb: the pointer of ringbuffer
* @param[in]      data: output from ringbuffer's data pointer
* @param[in]      data_length: read data buffer's length
*
* @retval         return rinbuffer's read size, -1 present data buffer's len is not enough
* @pre            use api (ipc_circular_buf_init) to initial ringbuffer pointer
* @post           none
*
* @implements
* @api
*
*/
sint32 ipc_circular_buf_get(IpcCircleBuffer* rb, char * data, sint32 len)
{
    sint32 store_len = 0;
    IpcRbElement* element;

    if (FALSE == circular_buf_empty(rb)) {
        element = (IpcRbElement*)(rb->buffer + rb->tail);
        store_len = element->length;
        if((sint32)element->length > len){
            return -1;
        }
        memcpy(data, element->DataBuffer, store_len);

        retreat_pointer(rb);
    }

    return store_len;
}

#ifdef __cplusplus
}
#endif