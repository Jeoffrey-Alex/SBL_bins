#include "BareTask_manage.h"
#include "timer.h"
#include "printf.h"
#include "irqchip.h"


static BARE_TASK_STRUCT g_bare_tasks[BARE_TASKS_MAX_NUM] = {0};
static u32 g_bare_tasks_cnt = 0;

static u64 volatile jiffies_64 = 0;


void task_manage_init(void)
{
	systick_init();
	//...

	return;
}

BARE_TASK_STRUCT * BareTask_create(BareTask_fn task_fn, const char *name, int period_ms, int prio, void *fn_Data)
{
	BARE_TASK_STRUCT * task = NULL;

	if(NULL == task_fn || NULL == name || period_ms <= 0 || (prio < BARE_TASK_PRI0_MIN || prio > BARE_TASK_PRI0_MAX)) {
		return NULL;
	}
	if(g_bare_tasks_cnt >= BARE_TASKS_MAX_NUM) {
		return NULL;
	}

	task = &g_bare_tasks[g_bare_tasks_cnt++];

	strncpy(task->name, name, ax_strlen(name)+1);
	task->task_fn = task_fn;
	task->period  = period_ms;
	task->prio    = prio;
	task->fn_Data = fn_Data;

	task->time_slice = (task->period * SYSTICK_HZ) / 1000;
	task->flags = 0;
	task->time_slice_cycle_delta = 0;
	task->time_slice_cycle_max_delta = 0;

	return task;
}

static void task_manage_interrupt(void)
{
	BARE_TASK_STRUCT * task = NULL;
	int i = 0;

	jiffies_64++;

	for(i = 0; i < BARE_TASKS_MAX_NUM; i++) {
		task = &g_bare_tasks[i];
		if(NULL == task->task_fn) {
			continue;
		}

		if(task->flags & BARE_TASK_FLAGS_NEED_RESCHED) {
			task->time_slice_cycle_delta++;
		}

		if(task->time_slice > 0) {
			task->time_slice--;
			if(0 == task->time_slice) {
				task->flags |= BARE_TASK_FLAGS_NEED_RESCHED;
			}
		}
	}

	return;
}

void task_manage_loop(void)
{
	static BARE_TASK_STRUCT * task_pick = NULL;
	BARE_TASK_STRUCT * task_each = NULL;
	int i = 0, ret = 0;

	/* pick next task */
	for(i = 0; i < BARE_TASKS_MAX_NUM; i++) {
		task_each = &g_bare_tasks[i];
		if(NULL == task_each->task_fn) {
			continue;
		}

		if(task_each->flags & BARE_TASK_FLAGS_NEED_RESCHED) {
			if( (NULL == task_pick)
				|| (task_each->prio > task_pick->prio)
				|| ((task_each->prio == task_pick->prio) && (task_each->time_slice_cycle_delta > task_pick->time_slice_cycle_delta)) ) {
				task_pick = task_each;
			}
		}
	}

	/* exec next task */
	if(task_pick) {
		ret = task_pick->task_fn(task_pick->fn_Data);
		if(ret) {
			printf("%s cycyle excute failed %d\n", task_pick->name, ret);
		}

		if(task_pick->time_slice_cycle_delta > task_pick->time_slice_cycle_max_delta) {
			task_pick->time_slice_cycle_max_delta = task_pick->time_slice_cycle_delta;
		}
		task_pick->time_slice_cycle_delta = 0;
		task_pick->flags &= (~BARE_TASK_FLAGS_NEED_RESCHED);
		task_pick->time_slice = (task_pick->period * SYSTICK_HZ) / 1000;
		task_pick = NULL;
	}

	return;
}

u64 get_jiffies(void)
{
	return jiffies_64;
}

u32 get_task_cycle_delta_cur(BARE_TASK_STRUCT * task)
{
	return task->time_slice_cycle_delta;
}

u32 get_task_cycle_delta_max(BARE_TASK_STRUCT * task)
{
	return task->time_slice_cycle_max_delta;
}

u32 dump_task_stats(BARE_TASK_STRUCT * task)
{
	if(NULL == task || NULL == task->task_fn) {
		return -EINVAL;
	}

	printf("[%s]: taskfn 0x%x  period %d  prio %d  fn_Data 0x%x\n",
			task->name, task->task_fn, task->period, task->prio, task->fn_Data);
	printf("                time_slice %d  flags 0x%x  time_slice_cycle_delta %d  time_slice_cycle_max_delta %d\n",
			task->time_slice, task->flags, task->time_slice_cycle_delta, task->time_slice_cycle_max_delta);

	return 0;
}

u32 dump_all_task_stats(void)
{
	BARE_TASK_STRUCT * task = NULL;
	int i = 0, ret = 0;

	printf("SYSTICK_HZ:%d, current jiffies:%d\n", SYSTICK_HZ, get_jiffies());

	for(i = 0; i < BARE_TASKS_MAX_NUM; i++) {
		task = &g_bare_tasks[i];

		ret = dump_task_stats(task);
		if(ret) {
			return ret;
		}
	}

	return 0;
}



#if !defined(BOARD_QEMU)

static void systick_Handler(void)
{
	writel(TIMER_INT_CLR_SET, TIMER_BASE_(SYSTICK_TMR32) + TIMER_INT_CLR);

	//printf("systick tmr%d int happened\n", SYSTICK_TMR32);
	task_manage_interrupt();

	return;
}

void systick_init(void)
{
	TMR32_INDEX index = SYSTICK_TMR32;

	timer_init(index);
	enable_timer_int(index, TMR32_BASE_CLK/SYSTICK_HZ);
	start_timer(index);

	request_irq(TIMER_IRQ_(index), systick_Handler);
	enable_irq(TIMER_IRQ_(index));

	printf("systick tmr%d init %dHz\n", index, SYSTICK_HZ);
}

#else
static void systick_Handler(void)
{
	struct cadence_ttc_regs *regs = (struct cadence_ttc_regs *)TIMER_BASE_(SYSTICK_TMR32);

	readl((u32)&regs->interrupt_status1);
	tick_cnt++;

	task_manage_interrupt();

	return;
}

void systick_init(void)
{
	TMR32_INDEX index = SYSTICK_TMR32;

	timer_init(index);
	enable_timer_int(index, TMR32_BASE_CLK/SYSTICK_HZ);

	request_irq(TTC_TIMER_IRQ_(index), systick_Handler);
	enable_irq(TTC_TIMER_IRQ_(index));

	start_timer(index);

	printf("systick tmr%d init %dHz\n", index, SYSTICK_HZ);
}
#endif