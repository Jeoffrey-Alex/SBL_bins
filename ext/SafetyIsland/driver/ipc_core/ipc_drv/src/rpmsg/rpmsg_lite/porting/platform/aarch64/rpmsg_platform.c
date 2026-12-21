#ifdef __cplusplus
extern "C"{
#endif

#include <stdio.h>
#include "rpmsg_platform.h"
#include "rpmsg_env.h"
#include "hwmailbox.h"
#include "Ipc.h"


static void *platform_lock;
#if defined(RL_USE_STATIC_API) && (RL_USE_STATIC_API == 1)
static LOCK_STATIC_CONTEXT platform_lock_static_ctxt;
#endif



inline void platfrom_generate_sw_mbox_handler(unsigned int vector_id)
{
    env_isr(vector_id);
}

static void platform_global_isr_disable(void)
{

}

static void platform_global_isr_enable(void)
{

}

int32_t platform_init_interrupt(uint32_t vector_id, void *isr_data)
{
    //env_lock_mutex(platform_lock);
    /* Register ISR to environment layer */
    env_register_isr(vector_id, isr_data);
    //env_unlock_mutex(platform_lock);

    return 0;
}

int32_t platform_deinit_interrupt(uint32_t vector_id)
{
    //env_lock_mutex(platform_lock);
    /* Unregister ISR from environment layer */
    env_unregister_isr(vector_id);
    //env_unlock_mutex(platform_lock);

    return 0;
}

int rpmsg_mbox_idx_xlate(int queue_idx, uint32_t virtqueue_idx){
    int mbox_idx = 0;
    mbox_idx = queue_idx * 2 + virtqueue_idx;
    return mbox_idx;
}

void platform_notify(uint32_t vector_id)
{
    env_lock_mutex(platform_lock);
    IpcRpmsgMboxInform(vector_id);
    env_unlock_mutex(platform_lock);
}

/**
 * platform_time_delay
 *
 * @param num_msec Delay time in ms.
 *
 * This is not an accurate delay, it ensures at least num_msec passed when return.
 */
void platform_time_delay(uint32_t num_msec)
{
    uint32_t loop = num_msec;
    /* There's some difference among toolchains, 3 or 4 cycles each loop */
    while (loop > 0U)
    {
        //__NOP();
        loop--;
    }
}

/**
 * platform_interrupt_enable
 *
 * Enable peripheral-related interrupt
 *
 * @param vector_id Virtual vector ID that needs to be converted to IRQ number
 *
 * @return vector_id Return value is never checked.
 *
 */
int32_t platform_interrupt_enable(uint32_t vector_id)
{
    //RL_ASSERT(0 < disable_counter);

    //platform_global_isr_disable();
    //disable_counter--;

    //if (disable_counter == 0)
    {
        //GIC_EnableIRQ(RL_GEN_SW_MBOX_IRQ);
    }
    //platform_global_isr_enable();

    //return ((int32_t)vector_id);
    return 0;
}

/**
 * platform_interrupt_disable
 *
 * Disable peripheral-related interrupt.
 *
 * @param vector_id Virtual vector ID that needs to be converted to IRQ number
 *
 * @return vector_id Return value is never checked.
 *
 */
int32_t platform_interrupt_disable(uint32_t vector_id)
{
    //RL_ASSERT(0 <= disable_counter);

    platform_global_isr_disable();
    /* virtqueues use the same GIC vector
       if counter is set - the interrupts are disabled */
    //if (disable_counter == 0)
    {
        //GIC_DisableIRQ(RL_GEN_SW_MBOX_IRQ);
    }
    //disable_counter++;
    platform_global_isr_enable();

    return ((int32_t)vector_id);
}

/**
 * platform_map_mem_region
 *
 * Dummy implementation
 *
 */
void platform_map_mem_region(uint32_t vrt_addr, uint32_t phy_addr, uint32_t size, uint32_t flags)
{
}

/**
 * platform_cache_all_flush_invalidate
 *
 * Dummy implementation
 *
 */
void platform_cache_all_flush_invalidate(void)
{
}

/**
 * platform_cache_disable
 *
 * Dummy implementation
 *
 */
void platform_cache_disable(void)
{
}

/**
 * platform_vatopa
 *
 * Dummy implementation
 *
 */
uintptr_t platform_vatopa(void* addr)
{
    uintptr_t phy_addr = (uintptr_t)(char*)addr;
    return phy_addr;
}

/**
 * platform_patova
 *
 * Dummy implementation
 *
 */
void* platform_patova(uintptr_t addr)
{
    return (void*)((char*)addr);
}

/**
 * platform_init
 *
 * platform/environment init
 */
int32_t platform_init(void)
{
    //gen_sw_mailbox_init((struct gen_sw_mbox *)RL_GEN_SW_MBOX_BASE);

    /* Create lock used in multi-instanced RPMsg */
#if defined(RL_USE_STATIC_API) && (RL_USE_STATIC_API == 1)
    if (0 != env_create_mutex(&platform_lock, 1, &platform_lock_static_ctxt))
#else
    if (0 != env_create_mutex(&platform_lock, 1))
#endif
    {
        return -1;
    }

    return 0;
}

/**
 * platform_deinit
 *
 * platform/environment deinit process
 */
int32_t platform_deinit(void)
{
    /* Delete lock used in multi-instanced RPMsg */
    //env_delete_mutex(platform_lock);
    //platform_lock = ((void *)0);

    return 0;
}


#ifdef __cplusplus
}
#endif