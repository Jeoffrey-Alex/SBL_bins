/**
*   @file    Spinlock.h
*   @version 1.0.0
*
*   @brief   AUTOSAR Base - BIP Memory and DMA mapping.
*   @details Memory mapping of the IP modules and DMA channels present on the M57H
*            hardware platform.
*
*   @addtogroup BASE_COMPONENT
*   @{
*/
/*==================================================================================================
*   Project              : AUTOSAR 4.4 MCAL
*   Platform             : M57H
*   Peripheral           : Spinlock
*   Dependencies         : none
*
*   Autosar Version      : 4.4.0
*   Autosar Revision     : ASR_REL_4_4_REV_0001
*   Autosar Conf.Variant :
*   SW Version           : 1.0.0
*   Build Version        : M57H_MCAL_1_0_0_RTM_ASR_REL_4_4_REV_0001_20240423
*
*   (c) Copyright (c) 2019-2024 Axera Semiconductor, Inc.
*       Copyright 2019-2024 AXERA.
*   All Rights Reserved.
==================================================================================================*/
/*==================================================================================================
==================================================================================================*/
/**
* @file        Spinlock.h
*
*/

/**
* @page misra_violations MISRA-C:2004 violations
*
* @section Spinlock_h_REF_1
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

#ifndef SPINLOCK_H
#define SPINLOCK_H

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
* @file        Spinlock.h
* @brief Include platform types
* @violates @ref Spinlock_h_REF_1 MISRA 2004 Required Rule 19.15, Repeated include file
*/
#include <cmn.h>
#include <core.h>
#include "Atomic.h"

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
#define TICKET_SHIFT 16

/*==================================================================================================
*                                             ENUMS
==================================================================================================*/

/*==================================================================================================
*                                 STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/
/**
 * @brief Ticket-based Spinlock Type with union for better abstraction.
 */
typedef struct {
    union {
        volatile uint32 slock;  /**< Combined lock value */
        struct {
            volatile uint16 owner;  /**< Current ticket being served */
            volatile uint16 next;   /**< Next ticket to be served */
        } tickets; /**< Ticket structure for lock management */
    };
} SpinlockType;

/*==================================================================================================
*                                 GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/

/*==================================================================================================
*                                     FUNCTION PROTOTYPES
==================================================================================================*/

/**
 * @brief Initializes the spinlock.
 *
 * @param lock Pointer to the spinlock structure.
 */
static inline void Spinlock_Init(SpinlockType *lock) {
    lock->tickets.next = 0;
    lock->tickets.owner = 0;
}

/**
 * @brief Acquires the spinlock.
 *
 * This function blocks until the lock is acquired.
 *
 * @param lock Pointer to the spinlock structure.
 */
static inline void Spinlock_Lock(SpinlockType *lock) {
    unsigned long tmp;
    uint32 newval;
    SpinlockType lockval;

    /* Atomically fetch and increment the next ticket */
    __asm__ __volatile__(
        "1: ldrex %0, [%3]\n"
        "   add %1, %0, %4\n"
        "   strex %2, %1, [%3]\n"
        "   teq %2, #0\n"
        "   bne 1b"
        : "=&r" (lockval), "=&r" (newval), "=&r" (tmp)
        : "r" (&lock->slock), "I" (1 << TICKET_SHIFT)
        : "memory", "cc");

    /* lockval is the value before the atomic operation is performed.
     * If next and owner are equal, it means there is no hot lock,
     * because they will definitely not be equal after the atomic operation is performed. */
    while (lockval.tickets.next != lockval.tickets.owner) {
        __asm__ __volatile__("wfe" ::: "memory");
        lockval.tickets.owner = READ_ONCE(lock->tickets.owner);
    }
    __asm__ __volatile__("dmb ish" ::: "memory");
}

/**
 * @brief Releases the spinlock.
 *
 * This function increments the owner ticket to allow the next thread to acquire the lock.
 *
 * @param lock Pointer to the spinlock structure.
 */
static inline void Spinlock_Unlock(SpinlockType *lock) {
    __asm__ __volatile__("dmb ish" ::: "memory");
    lock->tickets.owner++;
    __asm__ __volatile__("dsb ishst" ::: "memory");
    __asm__ __volatile__("sev" ::: "memory");
}

/**
 * @brief Tries to acquire the spinlock without blocking.
 *
 * @param lock Pointer to the spinlock structure.
 * @return Non-zero if the lock was successfully acquired, 0 otherwise.
 */
static inline int Spinlock_TryLock(SpinlockType *lock) {
    unsigned long contended, res;
    uint32 slock;

    /* Atomically fetch and increment the next ticket */
    do {
            __asm__ __volatile__(
            "	ldrex	%0, [%3]\n"
            "	mov	%2, #0\n"
            "	subs	%1, %0, %0, ror #16\n"
            "	it      eq\n"
            "	addeq	%0, %0, %4\n"
            "	it      eq\n"
            "	strexeq	%2, %0, [%3]"
            : "=&r" (slock), "=&r" (contended), "=&r" (res)
            : "r" (&lock->slock), "I" (1 << TICKET_SHIFT)
            : "cc");
    } while (res);

    if (!contended) {
        __asm__ __volatile__("dmb ish" ::: "memory");
        return 1;
    } else {
        return 0;
    }
}

/**
 * @brief Checks if the spinlock is currently locked.
 *
 * @param lock Pointer to the spinlock structure.
 * @return Non-zero if the spinlock is locked, 0 otherwise.
 */
static inline int Spinlock_IsLocked(const SpinlockType *lock) {
    return (READ_ONCE(lock->tickets.next) != READ_ONCE(lock->tickets.owner));
}

/**
 * @brief Acquires the spin lock (blocks until the lock is available).
 * @param lock Pointer to the SpinlockType representing the lock.
 */
static inline void Spinlock_LockIrq(SpinlockType *lock)
{
    local_irq_disable();
    Spinlock_Lock(lock);
}

/**
 * @brief Releases the spin lock.
 * @param lock Pointer to the SpinlockType representing the lock.
 */
static inline void Spinlock_UnlockIrq(SpinlockType *lock)
{
    Spinlock_Unlock(lock);
    local_irq_enable();
}

#ifdef __cplusplus
}
#endif

#endif /* #ifndef SPINLOCK_H */

/** @} */



