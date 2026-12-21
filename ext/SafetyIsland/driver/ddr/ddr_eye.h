#pragma once
#include	"ddrmc_common.h"

#ifndef _HS_DDR_EYE_H
#define _HS_DDR_EYE_H

//rdeye reg
#define DDRPHY_DS0_TMG_OFFSET 0x2100
#define DDRPHY_DS1_TMG_OFFSET 0x3100

#define DDRPHY_TMG_3_OFFSET 0x0c
#define DDRPHY_TMG_4_OFFSET 0x10

//wreye reg
#define DDRPHY_DS0_TMG1_OFFSET 0x2104
#define DDRPHY_DS1_TMG1_OFFSET 0x3104
#define DDRPHY_DS2_TMG1_OFFSET 0x4104
#define DDRPHY_DS3_TMG1_OFFSET 0x5104
#define wreye_vref_range 0x00 			//range0:0x00 range1:0x40
//#define wreye_vref_range 0x40 			//range0:0x00 range1:0x40


#define MAX_VREF_CNT 100
#define MAX_DELAY_CNT 800

#define RDEYE_BIST_CNT 6
#define RDEYE_PASS_CNT RDEYE_BIST_CNT
#define RDEYE_FAIL_CNT 0

enum EYE_MODE
{
	EYE_POS = 0,
	EYE_NEG
};

typedef struct EYE_TEST_PARA {
	u8 dqn;
	u8 dsn;
	u8 pos_neg;
	u8 vref_min;
	u8 vref_max;
	u8 vref_step;
	u16 delay_min;
	u16 delay_max;
	u16 delay_step;
}EYE_TEST_PARA_T;

typedef struct WREYE_TEST_PARA {
	u8 dqn;
	u8 dsn;
	u8 pos_neg;
	u8 vref_min;
	u8 vref_max;
	u8 vref_step;
	u16 delay_min;
	u16 delay_max;
	u16 delay_step;
}WREYE_TEST_PARA_T;

typedef struct EYE_TEST_RESULT {
	u32 succes_cnt;
	u32 fail_cnt;
}EYE_TEST_RESULT_T;

typedef struct EYE_INFO
{
	EYE_TEST_PARA_T para;
	EYE_TEST_RESULT_T result[MAX_VREF_CNT][MAX_DELAY_CNT];
}EYE_INFO_T;

void eyeScan_test(u32 rdeye);

#endif
