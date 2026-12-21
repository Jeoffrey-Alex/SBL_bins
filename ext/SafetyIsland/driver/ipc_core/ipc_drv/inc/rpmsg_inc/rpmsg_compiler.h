#ifndef RPMSG_COMPILER_H_
#define RPMSG_COMPILER_H_

#ifdef __cplusplus
extern "C"{
#endif


/* IAR ARM build tools */
#if defined(__ICCARM__)

#include <intrinsics.h>

#define MEM_BARRIER() __DSB()

#ifndef RL_PACKED_BEGIN
#define RL_PACKED_BEGIN __packed
#endif

#ifndef RL_PACKED_END
#define RL_PACKED_END
#endif

/* ARM GCC */
#elif defined(__CC_ARM) || (defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050))

#if (defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050))
#include <arm_compat.h>
#endif

#define MEM_BARRIER() __schedule_barrier()

#ifndef RL_PACKED_BEGIN
#define RL_PACKED_BEGIN _Pragma("pack(1U)")
#endif

#ifndef RL_PACKED_END
#define RL_PACKED_END _Pragma("pack()")
#endif

/* XCC HiFi4 */
#elif defined(__XCC__)

/*
 * The XCC HiFi4 compiler is compatible with GNU compiler, with restrictions.
 * For ARM __schedule_barrier, there's no identical intrinsic in HiFi4.
 * A complete synchronization barrier would require initialize and wait ops.
 * Here use NOP instead, similar to ARM __nop.
 */
#define MEM_BARRIER() __asm__ __volatile__("nop" : : : "memory")

#ifndef RL_PACKED_BEGIN
#define RL_PACKED_BEGIN
#endif

#ifndef RL_PACKED_END
#define RL_PACKED_END __attribute__((__packed__))
#endif

/* GNUC */
#elif defined(__GNUC__)

#if defined(__ARM_ARCH_8A)
#define MEM_BARRIER() __asm__ volatile("dsb sy" : : : "memory")
#else
#define MEM_BARRIER() __asm__ volatile("dsb" : : : "memory")
#endif

#ifndef RL_PACKED_BEGIN
#define RL_PACKED_BEGIN
#endif

#ifndef RL_PACKED_END
#define RL_PACKED_END __attribute__((__packed__))
#endif

#else
/* There is no default definition here to avoid wrong structures packing in case of not supported compiler */
#error Please implement the structure packing macros for your compiler here!
#endif

#ifdef __cplusplus
}
#endif

#endif /* RPMSG_COMPILER_H_ */
