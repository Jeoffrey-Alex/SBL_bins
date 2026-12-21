#ifndef __CRC_H__
#define __CRC_H__

#include "cmn.h"

enum crc_algo
{
    CRC8,
    CRC8_H2F,
    CRC16,
    CRC16_ARC,
    CRC32,
    CRC32_P4,
    CRC64,
    CRC_ALGO_MAX,
};

#define Crc_8_StartValue    0xFFU
#define Crc_8_Polynomial    0x1DU
#define Crc_8_Xor           0xFFU

#define Crc_8_H2FStartValue    0xFFU
#define Crc_8_H2FPolynomial    0x2FU
#define Crc_8_H2FXor           0xFFU

#define Crc_16_CCITTStartValue    0xFFFFU
#define Crc_16_CCITTPolynomial    0x1021U
#define Crc_16_CCITTXor           0x0000U

#define Crc_16_ARCStartValue    0x0U
#define Crc_16_ARCPolynomial    0x8005U
#define Crc_16_ARCXor           0x0000U

#define Crc_32_StartValue    0xFFFFFFFFU
#define Crc_32_Polynomial    0x04C11DB7U
#define Crc_32_Xor           0xFFFFFFFFU

#define Crc_32P4_StartValue    0xFFFFFFFFU
#define Crc_32P4_Polynomial    0xF4ACFB13U
#define Crc_32P4_Xor           0xFFFFFFFFU

#define Crc_64_StartValue    0xFFFFFFFFFFFFFFFFULL
#define Crc_64_Polynomial    0x42F0E1EBA9EA3693ULL
#define Crc_64_Xor           0xFFFFFFFFFFFFFFFFULL

void crc_init(int base, int axi_ostd);
int hard_crc_calc(enum crc_algo algo, u64 init_value, u64 addr, u32 size, u64 *crc);
int soft_crc_calc(enum crc_algo algo, u64 init_value, u64 buf, u32 len, u64 *crc);
int crc_test(void);
u32 reflectResult16(u32 data);
u32 reflectResult(u32 data);
u64 reflectResult64(u64 data);
void Crc_Stl_Wrback_Check(uint32 Set_Addr, uint32 Set_Val);
Std_ReturnType Crc_StlInit(uint32 Base_Addr);

#endif
