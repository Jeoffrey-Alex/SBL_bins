/**
*   @file    Atomic.h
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
*   Peripheral           : Atomic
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
* @file        Atomic.h
*
*/

/**
* @page misra_violations MISRA-C:2004 violations
*
* @section Atomic_h_REF_1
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

#ifndef ATOMIC_H
#define ATOMIC_H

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
* @file        Atomic.h
* @brief Include platform types
* @violates @ref Atomic_h_REF_1 MISRA 2004 Required Rule 19.15, Repeated include file
*/
#include <cmn.h>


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

#define READ_ONCE(x)   (*(volatile __typeof__(x) *)&(x))
#define WRITE_ONCE(x, val)  ((*(volatile __typeof__(x) *)&(x)) = (val))

#define Atomic_Get(v)    READ_ONCE((v)->counter)
#define Atomic_Set(v, i) WRITE_ONCE(((v)->counter), (i))

#define ATOMIC_DEC_NOT_ZERO(v) Atomic_FetchAddUnless((v), -1, 0)

/*==================================================================================================
*                                             ENUMS
==================================================================================================*/

/*==================================================================================================
*                                 STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/

/**
 * @brief 32-bit atomic type.
 */
typedef struct {
    sint32 counter;
} AtomicType;


/**
 * @brief 64-bit atomic type.
 */
typedef struct  __attribute__((aligned(8))) {
    sint64 counter;
} Atomic64Type;


/*==================================================================================================
*                                 GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/


/*==================================================================================================
*                                     FUNCTION PROTOTYPES
==================================================================================================*/

/* ================== Helper Macros ================== */

/* 32位原子操作宏 */
#define ATOMIC_OP(op, asm_op)                                           \
static inline void Atomic_##op(AtomicType *v, int i)                     \
{                                                                       \
    unsigned long tmp;                                                  \
    uint32 result;                                                      \
    __asm__ __volatile__(                                               \
        "1: ldrex %0, [%3]\n"                                            \
        "   " #asm_op " %0, %0, %4\n"                                     \
        "   strex %1, %0, [%3]\n"                                          \
        "   teq %1, #0\n"                                                 \
        "   bne 1b"                                                       \
        : "=&r" (result), "=&r" (tmp), "+Qo" ((v)->counter)              \
        : "r" (&(v)->counter), "Ir" (i)                                   \
        : "cc", "memory");                                               \
}

#define ATOMIC_OP_RETURN(op, asm_op)                                    \
static inline int Atomic_##op##Return(AtomicType *v, int i)              \
{                                                                       \
    unsigned long tmp;                                                  \
    int result;                                                         \
    __asm__ __volatile__(                                               \
        "1: ldrex %0, [%3]\n"                                            \
        "   " #asm_op " %0, %0, %4\n"                                     \
        "   strex %1, %0, [%3]\n"                                          \
        "   teq %1, #0\n"                                                 \
        "   bne 1b"                                                       \
        : "=&r" (result), "=&r" (tmp), "+Qo" ((v)->counter)              \
        : "r" (&(v)->counter), "Ir" (i)                                   \
        : "cc", "memory");                                               \
    return result;                                                      \
}

#define ATOMIC_FETCH_OP(op, asm_op)                                     \
static inline int Atomic_Fetch##op(AtomicType *v, int i)                 \
{                                                                       \
    unsigned long tmp;                                                  \
    uint32 result, val;                                                 \
    __asm__ __volatile__(                                               \
        "1: ldrex %0, [%4]\n"                                            \
        "   " #asm_op " %1, %0, %5\n"                                     \
        "   strex %2, %1, [%4]\n"                                          \
        "   teq %2, #0\n"                                                 \
        "   bne 1b"                                                       \
        : "=&r" (result), "=&r" (val), "=&r" (tmp), "+Qo" ((v)->counter)   \
        : "r" (&(v)->counter), "Ir" (i)                                   \
        : "cc", "memory");                                               \
    return result;                                                      \
}

/* 64位原子操作宏（采用有符号类型） */
#define ATOMIC64_OP(op, asm_op)                                         \
static inline void Atomic64_##op(Atomic64Type *v, sint64 i)               \
{                                                                       \
    unsigned long tmp;                                                  \
    sint64 result;                                                      \
    __asm__ __volatile__(                                               \
        "1: ldrexd %0, %H0, [%3]\n"                                       \
        "   " #asm_op " %Q0, %Q0, %Q4\n"                                  \
        "   adc %R0, %R0, %R4\n"                                           \
        "   strexd %1, %Q0, %R0, [%3]\n"                                   \
        "   teq %1, #0\n"                                                 \
        "   bne 1b"                                                       \
        : "=&r" (result), "=&r" (tmp), "+Qo" ((v)->counter)              \
        : "r" (&(v)->counter), "r" (i)                                    \
        : "cc", "memory");                                               \
}

#define ATOMIC64_OP_RETURN(op, asm_op)                                  \
static inline sint64 Atomic64_##op##Return(Atomic64Type *v, sint64 i)       \
{                                                                       \
    unsigned long tmp;                                                  \
    sint64 result;                                                      \
    __asm__ __volatile__(                                               \
        "1: ldrexd %0, %H0, [%3]\n"                                       \
        "   " #asm_op " %Q0, %Q0, %Q4\n"                                  \
        "   adc %R0, %R0, %R4\n"                                           \
        "   strexd %1, %Q0, %R0, [%3]\n"                                   \
        "   teq %1, #0\n"                                                 \
        "   bne 1b"                                                       \
        : "=&r" (result), "=&r" (tmp), "+Qo" ((v)->counter)              \
        : "r" (&(v)->counter), "r" (i)                                    \
        : "cc", "memory");                                               \
    return result;                                                      \
}

#define ATOMIC64_FETCH_OP(op, asm_op)                                   \
static inline sint64 Atomic64_Fetch##op(Atomic64Type *v, sint64 i)         \
{                                                                       \
    unsigned long tmp;                                                  \
    sint64 result, val;                                                 \
    __asm__ __volatile__(                                               \
        "1: ldrexd %0, %H0, [%4]\n"                                       \
        "   " #asm_op " %Q1, %Q0, %Q5\n"                                  \
        "   adc %R1, %R0, %R5\n"                                           \
        "   strexd %2, %Q1, %R1, [%4]\n"                                   \
        "   teq %2, #0\n"                                                 \
        "   bne 1b"                                                       \
        : "=&r" (result), "=&r" (val), "=&r" (tmp), "+Qo" ((v)->counter)   \
        : "r" (&(v)->counter), "r" (i)                                    \
        : "cc", "memory");                                               \
    return result;                                                      \
}

/* ================== 32-bit Atomic Operations ================== */

ATOMIC_OP(Add, add)
ATOMIC_OP(Sub, sub)
ATOMIC_OP_RETURN(Add, add)
ATOMIC_OP_RETURN(Sub, sub)
ATOMIC_FETCH_OP(Add, add)
ATOMIC_FETCH_OP(Sub, sub)

/**
 * @brief Atomically increments a 32-bit atomic variable.
 * @param v Pointer to the AtomicType variable.
 */
static inline void Atomic_Inc(AtomicType *v)
{
    Atomic_Add(v, 1);
}

/**
 * @brief Atomically decrements a 32-bit atomic variable.
 * @param v Pointer to the AtomicType variable.
 */
static inline void Atomic_Dec(AtomicType *v)
{
    Atomic_Sub(v, 1);
}

/**
 * @brief Atomically adds a value to a 32-bit atomic variable unless it equals a specific value.
 * @param v Pointer to the AtomicType variable.
 * @param a The value to add.
 * @param u The value to check against.
 * @return Non-zero if the addition was performed, zero otherwise.
 */
static inline int Atomic_FetchAddUnless(AtomicType *v, int a, int u)
{
    int old, tmp;
    __asm__ __volatile__(
        "1: ldrex %0, [%2]\n"
        "   teq %0, %3\n"
        "   beq 2f\n"
        "   add %0, %0, %4\n"
        "   strex %1, %0, [%2]\n"
        "   teq %1, #0\n"
        "   bne 1b\n"
        "2:"
        : "=&r" (old), "=&r" (tmp)
        : "r" (&(v)->counter), "r" (u), "r" (a)
        : "memory", "cc");
    return old != u;
}

/* ================== 64-bit Atomic Operations ================== */

ATOMIC64_OP(Add, add)
ATOMIC64_OP(Sub, sub)
ATOMIC64_OP_RETURN(Add, add)
ATOMIC64_OP_RETURN(Sub, sub)
ATOMIC64_FETCH_OP(Add, add)
ATOMIC64_FETCH_OP(Sub, sub)

/**
 * @brief Atomically increments a 64-bit atomic variable.
 * @param v Pointer to the Atomic64Type variable.
 */
static inline void Atomic64_Inc(Atomic64Type *v)
{
    Atomic64_Add(v, 1);
}

/**
 * @brief Atomically decrements a 64-bit atomic variable.
 * @param v Pointer to the Atomic64Type variable.
 */
static inline void Atomic64_Dec(Atomic64Type *v)
{
    Atomic64_Sub(v, 1);
}

/**
 * @brief Atomically adds a value to a 64-bit atomic variable unless it equals a specific value.
 * @param v Pointer to the Atomic64Type variable.
 * @param a The value to add.
 * @param u The value to check against.
 * @return Non-zero if the addition was performed, zero otherwise.
 */
static inline int Atomic64_FetchAddUnless(Atomic64Type *v, sint64 a, sint64 u)
{
    sint64 old;
    unsigned long tmp;
    __asm__ __volatile__(
        "1: ldrexd %0, %H0, [%2]\n"
        "   teq %Q0, %Q3\n"
        "   ite eq\n"
        "   teqeq %R0, %R3\n"
        "   beq 2f\n"
        "   adds %Q0, %Q0, %Q4\n"
        "   adc %R0, %R0, %R4\n"
        "   strexd %1, %Q0, %R0, [%2]\n"
        "   teq %1, #0\n"
        "   bne 1b\n"
        "2:"
        : "=&r" (old), "=&r" (tmp)
        : "r" (&(v)->counter), "r" (u), "r" (a)
        : "memory", "cc");
    return old != u;
}

#ifdef __cplusplus
}
#endif

#endif /* #ifndef ATOMIC_H */

/** @} */


