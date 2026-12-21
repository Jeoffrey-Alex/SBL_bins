#ifndef __FUSA_H__
#define __FUSA_H__

#include "Diag.h"
#include "Diag_Cfg.h"
#include "Fcu.h"

#define ECM_FAULT_A_IRQ    83
#define ECM_FAULT_B_IRQ    84

typedef int (*fusa_handler_t) (int hw_code, void *pdata);

void ecm_init(void);
void request_ecm(int hw_code, int uncorrectable, int fault_ab, fusa_handler_t handler, void *pdata);
void free_ecm(int hw_code, int uncorrectable);
void ecm_fault_inject(u32 hw_code);
void ecm_debounce_init(u32 enable, u32 threshold);
void ecm_fault_debounce_set(u32 hw_irq, u32 enable);
Std_ReturnType Ecm_StlInit(uint32 Base_Addr);
void Ecm_Stl_Wrback_Check(uint32 Set_Addr, uint32 Set_Val);
Std_ReturnType Fcu_StlInit(uint32 Base_Addr);
void Fcu_Stl_Wrback_Check(uint32 Set_Addr, uint32 Set_Val);

void clk_mnr_init(int base);
void clk_mnr_cfg(u32 rate, u32 debounce_mode, u32 debounce_num);
void clk_mnr_enable(u32 enable);
void clk_mnr_test(void);

#endif
