#include "irqchip.h"
#include "core.h"
#include "printf.h"


#ifdef CONFIG_SUPPORT_INTERRUPT

static struct gic_chip_data gic_data;

static void (*g_irqvector[MAX_NUM_IRQVECTOR])(void *data);
static void *g_irqdata[MAX_NUM_IRQVECTOR] = {NULL};

int request_irq_data(u32 irq_num, void *irq_handler, void *data)
{
	u32 irq = irq_num + 32;

	if (irq < 32 || irq > MAX_NUM_IRQVECTOR) {
		printf("request_irq irq_num:%d error\n", irq_num);
		return -EINVAL;
	}

	if (NULL == irq_handler) {
		printf("request_irq irq_num:%d irq_handler is NULL\n", irq_num);
		return -EFAULT;
	}

	g_irqvector[irq] = irq_handler;
	g_irqdata[irq]   = data;
	return 0;
}

int request_irq(u32 irq_num, void *irq_handler) 
{
	u32 irq = irq_num + 32;

	if (irq < 32 || irq > MAX_NUM_IRQVECTOR) {
		printf("request_irq irq_num:%d error\n", irq_num); 
		return -EINVAL;
	}

	if (NULL == irq_handler) {
		printf("request_irq irq_num:%d irq_handler is NULL\n", irq_num); 
		return -EFAULT;
	}

    g_irqvector[irq] = irq_handler;
    return 0;
}

int free_irq(u32 irq_num)
{
	u32 irq = irq_num + 32;

	if (irq < 32 || irq > MAX_NUM_IRQVECTOR) {
		printf("free_irq irq_num:%d error\n", irq_num); 
		return -EINVAL;
	}

    g_irqvector[irq] = NULL;
	if(NULL != g_irqdata[irq]) {
		g_irqdata[irq] = NULL;
	}

    return 0;
}

#if 0
static void print_arm_regs(struct pt_regs *regs)
{
	int i = 0;

	if (NULL == regs) {
		printf("print_arm_regs pt_regs is NULL\n"); 
		return;
	}

	for(i = 0; i < 13; i++)
	{
		printf("r%d: 0x%x  ", i, regs->uregs[i]); 
	}
	printf("\nsp: 0x%x  ",   regs->uregs[13]); 
	printf("lr: 0x%x  ",   regs->uregs[14]); 
	printf("pc: 0x%x  ",   regs->uregs[15]); 
	printf("cpsr: 0x%x  \n", regs->uregs[16]); 
}
#endif

void gic_handle_irq(struct pt_regs *regs)
{
	struct gic_chip_data *gic = &gic_data;
	void  *cpu_base    =  gic_data_cpu_base(gic);
	u32 irqstat = 0, irqnr = 0;

	if (NULL == cpu_base || NULL == regs) {
		printf("gic_handle_irq cpu_base or pt_regs is NULL\n"); 
		return;
	}

	// [GIC中断控制器]: 读 GICC_IAR 中断确认寄存器,  确认 中断ID
	irqstat = readl((u32)cpu_base + GIC_CPU_INTACK);
	irqnr = irqstat & GICC_IAR_INT_ID_MASK;  //0x3ff

	// SPI 类型 中断处理:
	if (irqnr >= 32 && irqnr < MAX_NUM_IRQVECTOR) {
		//print_arm_regs(regs);

		//调用 注册的中断处理函数
		if(NULL != g_irqvector[irqnr]) {
			g_irqvector[irqnr](g_irqdata[irqnr]);
		} else {
			printf("irq_num:%d interrupt happened, but irq_handler is not registered yet \n", irqnr - 32); 
		}
	} 

	//[GIC中断控制器]: 写 GICC_EOIR 中断结束寄存器, 以达到效果:  通知 CPU接口 已经完成了对指定中断的处理
	writel(irqnr, (u32)cpu_base + GIC_CPU_EOI);

	return;
}


int set_irq_trigger(u32 irq_num, u32 type)
{
	//参考 gic_set_type 实现： 写 GICD_ISENABLERn 对应对应IRQ的bit=1, 表示 允许转发 从 分发器 向 CPU接口
	struct gic_chip_data *gic = NULL;
	void  *base = NULL;
	u32 confmask = 0, confoff = 0, val = 0;
	u32 irq = irq_num + 32;

	if (irq < 32 || irq > MAX_NUM_IRQVECTOR) {
		printf("set_irq_trigger irq_num:%d error\n", irq_num); 
		return -EINVAL;
	}

	/* SPIs have restrictions on the supported types */
	if (type != IRQ_TYPE_LEVEL_HIGH && type != IRQ_TYPE_EDGE_RISING) {  //qemu测试: uart0 rx 四种方式 配了 都能触发, LGA haps 待测 xx
		printf("GIC SPIs only support IRQ_TYPE_LEVEL_HIGH or IRQ_TYPE_EDGE_RISING \n"); 
		return -EPERM;
	}

	gic = &gic_data;
	base = gic_data_dist_base(gic);
	if (NULL == base) {
		printf("set_irq_trigger base is NULL\n"); 
		return -EFAULT;
	}

	confmask = 0x2 << ((irq % 16) * 2);
	confoff = (irq / 16) * 4;

	val = readl((u32)base + GIC_DIST_CONFIG + confoff);
	if (type & IRQ_TYPE_LEVEL_MASK) {
		val &= ~confmask;      //bit2F+1 = 0
	} else { /* equivalent to (type & IRQ_TYPE_EDGE_BOTH) */
		val |= confmask;       //bit2F+1 = 1
	}
	writel(val, (u32)base + GIC_DIST_CONFIG + confoff);

	return 0;
}

void enable_irq(u32 irq_num)
{
	//参考 gic_unmask_irq 实现： 写 GICD_ISENABLERn 对应对应IRQ的bit=1, 表示 允许转发 从 分发器 向 CPU接口
	struct gic_chip_data *gic = NULL;
	u32 mask = 0;
	u32 irq = irq_num + 32;

	if (irq < 32 || irq > MAX_NUM_IRQVECTOR) {
		printf("enable_irq irq_num:%d error\n", irq_num); 
		return;
	}

	gic = &gic_data;
	mask = 1 << (irq % 32);
	writel(mask, (u32)gic_data_dist_base(gic) + GIC_DIST_ENABLE_SET + (irq / 32) * 4);
}

void disable_irq(u32 irq_num) 
{
	//参考 gic_mask_irq 实现: 写 GICD_ICENABLERn 对应对应IRQ的bit=1, 表示 禁止转发 从 分发器 向 CPU接口 
	struct gic_chip_data *gic = NULL;
	u32 mask = 0;
	u32 irq = irq_num + 32;

	if (irq < 32 || irq > MAX_NUM_IRQVECTOR) {
		printf("disable_irq irq_num:%d error\n", irq_num); 
		return;
	}

	gic = &gic_data;
	mask = 1 << (irq % 32);
	writel(mask, (u32)gic_data_dist_base(gic) + GIC_DIST_ENABLE_CLEAR + (irq / 32) * 4);
}



static int gic_dist_init(struct gic_chip_data *gic)
{
	u32 gic_irqs = 0;
	void  *base = NULL;
	u32 cpumask = 0, i = 0;

	if(NULL == gic) {
		printf("gic_dist_init gic is NULL\n"); 
		return -EFAULT;
	}

	gic_irqs = gic->gic_irqs;
	base = gic_data_dist_base(gic);
	if(NULL == base) {
		printf("gic_dist_init base is NULL\n"); 
		return -EFAULT;
	}

	//[GIC 分发器 写]:  GICD_CTLR = 0x0  关闭 组0/1 Pending中断 从 Distributor 到  CPU interfaces 的转发
	writel(GICD_DISABLE, (u32)base + GIC_DIST_CTRL);

	//[GIC 分发器 写]:  GICD_ITARGETSRn = cpumask  设置所有IRQ(仅 SPI) 的转发Core列表: 实际读出 cpumask = 0x01010101, 即所有SPI中断转发core列表 只有当前的Core0
	cpumask = CPUMASK_CPU0<<24 | CPUMASK_CPU0<<16 | CPUMASK_CPU0<<8 | CPUMASK_CPU0;
	for (i = 32; i < gic_irqs; i += 4) {
		writel(cpumask, (u32)base + GIC_DIST_TARGET + i * 4 / 4);
	}

	//[GIC 分发器 写]: GICD_ICFGRn = 0  设置所有IRQ(仅 SPI) 中断是 电平敏感的 
	// Set all global interrupts to be level triggered, active low.
	for (i = 32; i < gic_irqs; i += 16) {
	    writel(GICD_INT_ACTLOW_LVLTRIG, (u32)base + GIC_DIST_CONFIG + i / 4);
	}

	//[GIC 分发器 写]: GICD_IPRIORITYRn = 0xa0a0a0a0  设置所有IRQ(仅 SPI) 8位中断优先级 = 0xa0 = 160 
	// Set priority on all global interrupts
	for (i = 32; i < gic_irqs; i += 4) {
	    writel(GICD_INT_DEF_PRI_X4, (u32)base + GIC_DIST_PRI + i);
	}

	//[GIC 分发器 写]:  GICD_ICACTIVERn = 0xffffffff    所有IRQ(仅 SPI) 清除自己的Active状态, 该寄存器 用于保存和恢复GIC状态
	//[GIC 分发器 写]:  GICD_ICENABLERn = 0xffffffff    所有IRQ(仅 SPI) 禁止转发 从 分发器 向 CPU接口   
	// Deactivate and disable all SPIs. 
	//   Leave the PPI and SGIs alone as they are in the redistributor registers on GICv3.
	for (i = 32; i < gic_irqs; i += 32) {
	    writel(GICD_INT_EN_CLR_X32, (u32)base + GIC_DIST_ACTIVE_CLEAR + i / 8);
	    writel(GICD_INT_EN_CLR_X32, (u32)base + GIC_DIST_ENABLE_CLEAR + i / 8);
	}

	//[GIC 分发器 写]:  GICD_CTLR = 0x1  开启 组0 Pending中断 从 Distributor 到  CPU interfaces 的转发;    组0 默认 non-secure, 组1不管
	writel(GICD_ENABLE, (u32)base + GIC_DIST_CTRL);

	return 0;
}

static int gic_cpu_init(struct gic_chip_data *gic)
{
	void  *dist_base = NULL;
	void  *cpu_base  = NULL;
	u32 i = 0, bypass = 0;

	if(NULL == gic) {
		printf("gic_cpu_init gic is NULL\n"); 
		return -EFAULT;
	}

	dist_base = gic_data_dist_base(gic);
	cpu_base  = gic_data_cpu_base(gic);
	if(NULL == dist_base || NULL == cpu_base) {
		printf("gic_cpu_init dist_base or cpu_base is NULL\n"); 
		return -EFAULT;
	}

	//[GIC 分发器 写]:  GICD_ICACTIVERn = 0xffffffff    所有 IRQ(仅 SGI PPI) 清除自己的Active状态, 该寄存器 用于保存和恢复GIC状态
    //[GIC 分发器 写]:  GICD_ICENABLERn = 0xffffffff    所有 IRQ(仅 SGI PPI) 禁止转发 从 分发器 向 CPU接口   
	writel(GICD_INT_EN_CLR_X32, (u32)dist_base + GIC_DIST_ACTIVE_CLEAR);
	writel(GICD_INT_EN_CLR_X32, (u32)dist_base + GIC_DIST_ENABLE_CLEAR);

	//[GIC 分发器 写]: GICD_IPRIORITYRn = 0xa0a0a0a0  设置所有 IRQ(仅 SGI PPI) 8位中断优先级 = 0xa0 = 160
	for (i = 0; i < 32; i += 4) {
		writel(GICD_INT_DEF_PRI_X4, (u32)dist_base + GIC_DIST_PRI + i * 4 / 4);
	}


	//[GIC CPU接口 写]: GICC_PMR = 0xf0   中断优先级过滤器 = 0xf0 = 240, 只有优先级高(优先级越高, 优先级值越低)于此寄存器中的值的中断 才会向处理器发出信号
	writel(GICC_INT_PRI_THRESHOLD, (u32)cpu_base + GIC_CPU_PRIMASK);

	//[GIC CPU接口 写]: GICC_APR0 = 0x0   设置 组0 Active 优先级 = 0 (它们支持在电源管理实现中 保留和恢复 Active 优先级)  
	for (i = 0; i < 4; i++)  {
		writel(0, (u32)cpu_base + GIC_CPU_ACTIVEPRIO + i * 4);
	}

	//[GIC CPU接口 写]: GICC_CTLR BIT0=1  使能 组0 的中断转发: 从 CPU interfaces 到 连接Core        组0 默认 non-secure, 组1不管
	bypass = readl((u32)cpu_base + GIC_CPU_CTRL);
	bypass &= GICC_DIS_BYPASS_MASK;  // &= 0x1e0 , GICC_ENABLE 即 0x1
	writel(bypass | GICC_ENABLE, (u32)cpu_base + GIC_CPU_CTRL);   //M76 实测 读出 0x61, 并且 gic_of_setup 刚开始 就已经是 0x60, 但该寄存器Reset值=0x0 (怀疑uboot下 有设置 IRQBypDisGrp0=1, FIQBypDisGrp0=1)

	return 0;
}


int gic_of_init(void)
{
	struct gic_chip_data *gic = NULL;
	int gic_irqs = 0;
	int ret = 0;

	gic = &gic_data;
	if(Core_ID_0 == GetCoreID())
	{
		gic->raw_dist_base = (void *)CONFIG_GIC0_DIST_ADDR;
		gic->raw_cpu_base  = (void *)CONFIG_GIC0_CPU_ADDR;
	} else if(Core_ID_1 == GetCoreID()){
		gic->raw_dist_base = (void *)CONFIG_GIC1_DIST_ADDR;
		gic->raw_cpu_base  = (void *)CONFIG_GIC1_CPU_ADDR;
	} else {
		return -ENODEV;
	}

	//读 GICD_TYPER ITLinesNumber  计算 GIC支持的中断id的最大数目 = 32*(GICD_TYPER ITLinesNumber + 1) //M76 = 256   LGA qemu = 512  LGA haps 待测 = xx 
	gic_irqs = readl((u32)gic_data_dist_base(gic) + GIC_DIST_CTR) & 0x1f;
	gic->gic_irqs = (gic_irqs + 1) * 32; 

	ret = gic_dist_init(gic);
	if(0 != ret) {
		printf("gic_dist_init failed ret:%d\n", ret); 
		return ret;
	}

	ret = gic_cpu_init(gic);
	if(0 != ret) {
		printf("gic_cpu_init failed ret:%d\n", ret); 
		return ret;
	}

	return 0;
}


int irqchip_init(void)
{
	int ret = 0;

	ret = gic_of_init();
	if(0 != ret) {
		printf("gic_of_init failed ret:%d\n", ret); 
		return ret;
	}

	local_irq_enable();

	return 0;
}

#endif