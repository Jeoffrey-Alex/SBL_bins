#include "hw_spinlock.h"
#include "cmn.h"
#include "timer.h"
#include "core.h"
#include "printf.h"

#define HWSPINLOCK_BASE_ADDR (0x6a1000)
#define HWSPINLOCK_COM_ADDR  (0x600000)
#define RST_OFFSET           (0x128)
#define CLK_EB_OFFSET        (0x48)

#define KEY_SET_OFFSET      (3)
#define LOCK_BIT            (1 << 2)
#define LOCK_REG(_x_)       (((_x_) << KEY_SET_OFFSET))
#define UNLOCK_REG(_x_)     (((_x_) << KEY_SET_OFFSET) | LOCK_BIT)

#define RST_BIT             (20)
#define CLK_BIT             (10)
#define KEY_NUM             (32)

#define MASTER_ID_BIT_MASK  (0x1F)
#define LOCK_FLAG           (0xFFFF)
#define MASTER_OFFSET       (16)

#define R_CORE1_ID          (1)
#define R_CORE2_ID          (2)

enum{
    PRINT_LOCK = 0,
    MAX_LOCK
};

/* temp version */
void hw_spinlock_init(void) {
    u32 val;
    val = readl(HWSPINLOCK_COM_ADDR + RST_OFFSET);
    val &= ~(1 << RST_BIT);
    writel(val, HWSPINLOCK_COM_ADDR + RST_OFFSET);

    val = readl(HWSPINLOCK_COM_ADDR + CLK_EB_OFFSET);
    val |= 1 << CLK_BIT;
    writel(val, HWSPINLOCK_COM_ADDR + CLK_EB_OFFSET);
}

/*
get key
@return 0-get key fail, 1-get key success
*/
static int s_test_num = 0;
int hwspinlock_lock(int idx) {
    u32 val;
    do {
        val = readl(HWSPINLOCK_BASE_ADDR + LOCK_REG(idx));
        if(val){
            s_test_num++;
        }
    } while(val);

    return 1;
}

/*
get key while(1) version
@return 0-get key fail, 1-get key success
*/
int hwspinlock_lock_timeout(int idx, u32 timeout_us, int* master_id) {
    u32 val;
    do {
        val = readl(HWSPINLOCK_BASE_ADDR + LOCK_REG(idx));
        if (!val) {
            if(master_id){
                *master_id = -1;
            }
            return 1;
        }
        if (timeout_us) {
            udelay(1);
        }
    } while(timeout_us--);

    if (master_id) {
        *master_id = MASTER_ID_BIT_MASK & (val >> MASTER_OFFSET);
    }

    return 0;
}

void hwspinlock_unlock(int idx) {
    u32 val = 0;
    int core_id = GetCoreID() + 1;
    val = (core_id << MASTER_OFFSET) | LOCK_FLAG;
    writel(val, HWSPINLOCK_BASE_ADDR + UNLOCK_REG(idx));
}

void printf_lock(void) {
    hwspinlock_lock(PRINT_LOCK);
}

void printf_unlock(void) {
    hwspinlock_unlock(PRINT_LOCK);
}

int hwspinlock_cv_test(void) {
    int i;
    int err = 0;
    int master_id = -1;
    int ret;
    int cmp_core_id = 0;
    if (0 == GetCoreID()) {
        cmp_core_id = R_CORE1_ID;
    } else if (1 == GetCoreID()) {
        cmp_core_id = R_CORE2_ID;
    } else {
        printf("core id strange[0x%x]\n", GetCoreID());
    }

    for (i = 0; i < KEY_NUM; i++)
    {
        ret = hwspinlock_lock_timeout(i, 0, &master_id);
        if (!ret) {
            printf("get key test fail, idx(%d),master id is %d\n", i, master_id);
            err++;
        }
    }

    for (i = 0; i < KEY_NUM; i++)
    {
        ret = hwspinlock_lock_timeout(i, 0, &master_id);
        if (ret) {
            printf("get key again test fail, idx(%d)-locking master_id(%d)\n", i, master_id);
            err++;
        }
        if (master_id != cmp_core_id) {
            printf("get key again master id error, %d-%d\n", master_id, cmp_core_id);
            err++;
        }
    }

    /* unlock test */
    for (i = 0; i < KEY_NUM; i++)
    {
        hwspinlock_unlock(i);
        ret = hwspinlock_lock_timeout(i, 0, &master_id);
        if (!ret) {
            printf("lock and get key test fail, idx(%d), master id is %d\n", i, master_id);
            err++;
        }
        hwspinlock_unlock(i);
    }

    if (err) {
        printf("core[%d]-hwspinlock test fail\n", GetCoreID());
    } else {
        printf("core[%d]-hwspinlock test success\n", GetCoreID());
    }

    return 0;
}

/* abandon case, handshake with a core test */
int multicore_lock_test(void) {
    int ret = 0;
    int master_id = -1;
    mdelay(200);
    for (int i = 0; i < KEY_NUM; i++) {
        if (0 == GetCoreID()) {
            ret = hwspinlock_lock_timeout(i, 100, &master_id);
            if (!ret) {
                printf("R0 can't get key:%d? error\n", i);
            } else {
                hwspinlock_lock_timeout(i, 100, &master_id);
                printf("R0 get key:%d success\n", i);
            }
        } else {
            ret = hwspinlock_lock_timeout(i, 0, &master_id);
            if (ret) {
                printf("R1 can get key:%d? error\n", i);
            } else {
                printf("R1 can't get key:%d is right, lock master id is %d\n", i, master_id);
            }
            hwspinlock_unlock(i);
            ret = hwspinlock_lock_timeout(i, 0, &master_id);
            if (ret) {
                printf("R1 unlock key:%d success? error\n", i);
            } else {
                printf("R1 can't unlock key:%d is right, lock master id is %d\n", i, master_id);
            }
        }
    }
    return 0;
}
/* abandon case */
void multicore_lock_test2(void) {
    int ret = -1;
    int master_id = -1;
    mdelay(5000);

    if (0 == GetCoreID()) {
        for(int i = 0 ;i < KEY_NUM; i++) {
            hwspinlock_unlock(i);
            ret = hwspinlock_lock_timeout(i, 100, &master_id);
            if (!ret) {
                printf("R0 can't get key:%d? unlock error, master id is %d\n", i, master_id);
            } else {
                hwspinlock_lock_timeout(i, 100, &master_id);
                printf("R0 get key:%d again unlock success. \n", i);
            }
            hwspinlock_unlock(i);
        }
    }
}
