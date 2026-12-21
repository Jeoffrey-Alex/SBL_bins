#ifndef __HWSPINLOCK_H_
#define __HWSPINLOCK_H_
#include "cmn.h"

void hw_spinlock_init(void);
/* maybe useless? */
int hwspinlock_lock(int idx);
int hwspinlock_lock_timeout(int idx, u32 timeout_us, int* master_id);
void hwspinlock_unlock(int idx);
void printf_lock(void);
void printf_unlock(void);


#endif