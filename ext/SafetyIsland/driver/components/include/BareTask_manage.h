#ifndef __BARETASK_MANAGE_H__
#define __BARETASK_MANAGE_H__

#include "cmn.h"


#define TASK_NAME_MAX_LEN   (24)
#define BARE_TASK_PRI0_MAX  (63)
#define BARE_TASK_PRI0_MIN  (0)

#define BARE_TASK_FLAGS_NEED_RESCHED  BIT(0)

#define BARE_TASKS_MAX_NUM  (64)

typedef int (*BareTask_fn)(void *data);

typedef struct bare_task_struct {
	char name[TASK_NAME_MAX_LEN];
	BareTask_fn task_fn;/* cycle task fn */
	int  period;        /* cycle task period(ms) */
	int  prio;          /* cycle task pri: the large the pri, the higher the task priority*/
	void *fn_Data;      /* cycle task fn input data*/

	int  time_slice;
	u32  flags;
	u32  time_slice_cycle_delta;
	u32  time_slice_cycle_max_delta;
} BARE_TASK_STRUCT;



void systick_init(void);

void task_manage_init(void);
void task_manage_loop(void);
BARE_TASK_STRUCT * BareTask_create(BareTask_fn task_fn, const char *name, int period_ms, int prio, void *fn_Data);

u64 get_jiffies(void);
u32 get_task_cycle_delta_cur(BARE_TASK_STRUCT * task);
u32 get_task_cycle_delta_max(BARE_TASK_STRUCT * task);
u32 dump_task_stats(BARE_TASK_STRUCT * task);
u32 dump_all_task_stats(void);

#endif
