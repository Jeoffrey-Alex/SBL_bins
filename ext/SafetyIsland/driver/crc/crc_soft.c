#include "cmn.h"
#include "common_spl.h"
#include "timer.h"
#include "irqchip.h"
#include "crc.h"
#include "printf.h"

#define INLINE inline

typedef struct {
    uint32_t low;
    uint32_t high;
} uint64_split;

uint64_split shift_left64(uint64_split a, uint32 shift) {
    uint64_split result = {0, 0};
    if (shift < 32) {
        result.high = (a.high << shift) | (a.low >> (32 - shift));
        result.low = a.low << shift;
    } else {
        result.high = a.low << (shift - 32);
    }
    return result;
}

uint64_split xor64(uint64_split a, uint64_split b) {
    return (uint64_split){a.low ^ b.low, a.high ^ b.high};
}

/** @brief Reflects the indata bit by bit
 *
 *  @param data Input data
 *
 *  @return reflected data
 */
static INLINE uint8 reflectInData(uint8 data)
{
    uint8 reflection = 0x00;
    uint8 bit;
    uint32 tmpData = data;

    for (bit = 0; bit < 8; bit++) {

        if ((tmpData & 0x01U) != 0) {
            reflection |= (uint8)(1U << (7U-bit));
        }

        tmpData = (tmpData >> 1U);
    }

    return reflection;
}

/** @brief Reflects the result bit by bit
 *
 *  @param data Input data
 *
 *  @return reflected data
 */
u32 reflectResult(u32 data)
{
    uint32 reflection = 0x00000000U;
    uint8 bit;
    uint32 tmpData = data;

    for (bit = 0; bit < 32; bit++) {

        /* Set reflection  */
        if ((tmpData & 0x01U) != 0) {
            reflection |= (1UL << (31UL - bit));
        }

        tmpData = tmpData >> 1;
    }

    return reflection;
}

u32 reflectResult16(u32 data)
{
    uint32 reflection = 0x00000000U;
    uint8 bit;
    uint32 tmpData = data;

    for (bit = 0; bit < 16; bit++) {

        /* Set reflection  */
        if ((tmpData & 0x01U) != 0) {
            reflection |= (1UL << (15UL - bit));
        }

        tmpData = tmpData >> 1;
    }

    return reflection;
}

static INLINE uint64_split reflectResult_64(uint64_split data)
{
    uint64_split reflection = {0, 0};
    uint8 bit;
    uint64_split tmpData = data;

    for (bit = 0; bit < 64; bit++) {
        if (bit < 32) {
            /* Set reflection  */
            if ((tmpData.low & 0x01U) != 0) {
                reflection.high |= (1U << (31 - bit));
            }
            tmpData.low >>= 1;
        } else {
            /* Set reflection  */
            if ((tmpData.high & 0x01U) != 0) {
                reflection.low |= (1U << (63 - bit));
            }
            tmpData.high >>= 1;
        }
    }

    return reflection;
}

u64 reflectResult64(u64 data)
{
    uint64_split ret = {data & 0xFFFFFFFF, data >> 32};
    ret = reflectResult_64(ret);
    return (u64)ret.high << 32 | ret.low;
}

static uint32_t crc8(uint8_t *message, uint32_t nBytes, uint8 start, uint8 poly)
{
    uint8  remainder = start;
    uint8  bit;
    const uint8 topbit = 0x80;

    /* @req SWS_BSW_00212 NULL pointer checking */
    /* @CODECOV:PARAMETER_VALIDATION_PRIVATE_FUNCTION:This will always be TRUE due to already validated in public function */
    if (message != NULL_PTR) {
        /* Perform modulo-2 division, a byte at a time. */
        for (uint32 byte = 0; byte < nBytes; byte++) {
            /* Bring the next byte into the remainder. */
            remainder ^= *message;
            message++;

            /* Perform modulo-2 division, a bit at a time. */
            for (bit = 8; bit > 0; bit--) {

                /* Try to divide the current data bit. */
                if ((remainder & topbit) != 0u) {
                    remainder = (uint8)(remainder << 1u) ^ poly;
                }
                else {
                    remainder = (uint8)(remainder << 1u);
                }
            }
        }
    }

    remainder = remainder ^ 0xff;

    return remainder;
}

static uint32_t Crc_CalculateCRC8(uint8_t *message, uint32_t nBytes, uint8 start)
{
    return crc8(message, nBytes, start, Crc_8_Polynomial);
}

static uint32_t Crc_CalculateCRC8H2F(uint8_t *message, uint32_t nBytes, uint8 start)
{
    return crc8(message, nBytes, start, Crc_8_H2FPolynomial);
}

static uint16 calculateCRC16(const uint8* message, uint32 nBytes, uint16 start)
{
    uint16 remainder = start;
    uint8  bit;
    const uint16 topbit = 0x8000;

    /* @req SWS_BSW_00212 NULL pointer checking */
    /* @CODECOV:PARAMETER_VALIDATION_PRIVATE_FUNCTION:This will always be TRUE due to already validated in public function */
    if (message != NULL_PTR) {
        /* Perform modulo-2 division, a byte at a time. */
        for (uint32 byte = 0; byte < nBytes; byte++) {
            /* Bring the next byte into the remainder. */
            uint16 messageToShift = *message;
            remainder ^= (uint16)(messageToShift << 8u);
            message++;

            /* Perform modulo-2 division, a bit at a time. */
            for (bit = 8; bit > 0; bit--) {

                /* Try to divide the current data bit. */
                if ((remainder & topbit) != 0) {
                    remainder = (uint16)(remainder << 1u) ^ Crc_16_CCITTPolynomial;
                }
                else {
                    remainder = (uint16)(remainder << 1u);
                }
            }
        }
    }

    return remainder ^ Crc_16_CCITTXor;
}

static uint16 calculateCRC16ARC(const uint8* message, uint32 nBytes, uint16 start)
{
    uint16 remainder = reflectResult16(start);
    uint8  bit;
    const uint16 topbit = 0x8000;

    /* @req SWS_BSW_00212 NULL pointer checking */
    /* @CODECOV:PARAMETER_VALIDATION_PRIVATE_FUNCTION:This will always be TRUE due to already validated in public function */
    if (message != NULL_PTR) {
        /* Perform modulo-2 division, a byte at a time. */
        for (uint32 byte = 0; byte < nBytes; byte++) {
            /* Bring the next byte into the remainder. */
            uint16 messageToShift = reflectInData(*message);
            remainder ^= (uint16)(messageToShift << 8u);
            message++;

            /* Perform modulo-2 division, a bit at a time. */
            for (bit = 8; bit > 0; bit--) {

                /* Try to divide the current data bit. */
                if ((remainder & topbit) != 0) {
                    remainder = (uint16)(remainder << 1u) ^ Crc_16_ARCPolynomial;
                }
                else {
                    remainder = (uint16)(remainder << 1u);
                }
            }
        }
    }

    return reflectResult16(remainder) ^ Crc_16_ARCXor;
}

/** @brief Calculation of 32-bit CRC,
 *         used to compare result with the table lookup in the actual implementation in the CRC module.
 *
 *  @param message Pointer to start address of data block to be calculated.
 *  @param nBytes Length of data block to be calculated in bytes.
 *  @param start Start value when the algorithm starts.
 *
 *  @return 32 bit result of CRC calculation.
 */
static uint32 calculateCRC32(const uint8* message, uint32 nBytes, uint32 start)
{
    uint32 remainder = reflectResult(start);
    uint8  bit;
    const uint32  topbit = 0x80000000U;

    /* @req SWS_BSW_00212 NULL pointer checking */
    /* @CODECOV:PARAMETER_VALIDATION_PRIVATE_FUNCTION:This will always be TRUE due to already validated in public function */
    if (message != NULL_PTR) {
        /* Perform modulo-2 division, a byte at a time. */
        for (uint32 byte = 0; byte < nBytes; byte++) {
            /* Bring the next byte into the remainder. */
            uint32 reflectedData = reflectInData(*message);
            remainder ^= (reflectedData << 24u);
            message++;

            /* Perform modulo-2 division, a bit at a time. */
            for (bit = 8; bit > 0; bit--) {

                /* Try to divide the current data bit. */
                if ((remainder & topbit) != 0) {
                    remainder = (remainder << 1u) ^ Crc_32_Polynomial;
                }
                else {
                    remainder = (remainder << 1u);
                }
            }
        }
    }

    return reflectResult(remainder) ^ Crc_32_Xor;
}

/** @brief Calculation of 32-bit CRC,
 *         used to compare result with the table lookup in the actual implementation in the CRC module.
 *
 *  @param message Pointer to start address of data block to be calculated.
 *  @param nBytes Length of data block to be calculated in bytes.
 *  @param start Start value when the algorithm starts.
 *
 *  @return 32 bit result of CRC calculation.
 */
static uint32 calculateCRC32P4(const uint8* message, uint32 nBytes, uint32 start)
{
    uint32 remainder = reflectResult(start);
    uint8  bit;
    const uint32  topbit = 0x80000000U;

    /* @req SWS_BSW_00212 NULL pointer checking */
    /* @CODECOV:PARAMETER_VALIDATION_PRIVATE_FUNCTION:This will always be TRUE due to already validated in public function */
    if (message != NULL_PTR) {
        /* Perform modulo-2 division, a byte at a time. */
        for (uint32 byte = 0; byte < nBytes; byte++) {
            /* Bring the next byte into the remainder. */
            uint32 reflectedData = reflectInData(*message);
            remainder ^= (reflectedData << 24u);
            message++;

            /* Perform modulo-2 division, a bit at a time. */
            for (bit = 8; bit > 0; bit--) {

                /* Try to divide the current data bit. */
                if ((remainder & topbit) != 0) {
                    remainder = (remainder << 1u) ^ Crc_32P4_Polynomial;
                }
                else {
                    remainder = (remainder << 1u);
                }
            }
        }
    }

    return reflectResult(remainder) ^ Crc_32P4_Xor;
}

static uint64 calculateCRC64(const uint8* message, uint32 nBytes, uint64 start) {
    uint64_split start_tmp;
    uint64_split remainder;
    uint8_t bit;
    const uint64_split topbit = {0x00000000, 0x80000000};
    const uint64_split crc64_Polynomial = {Crc_64_Polynomial & 0xFFFFFFFF, Crc_64_Polynomial >> 32};
    const uint64_split crc_64_Xor = {Crc_64_Xor & 0xFFFFFFFF, Crc_64_Xor >> 32};

    start_tmp.high = start >> 32;
    start_tmp.low = start & 0xFFFFFFFF;
    remainder = reflectResult_64(start_tmp);

    /* @req SWS_BSW_00212 NULL pointer checking */
    /* @CODECOV:PARAMETER_VALIDATION_PRIVATE_FUNCTION:This will always be TRUE due to already validated in public function */
    if (message != NULL_PTR) {
        /* Perform modulo-2 division, a byte at a time. */
        for (uint32 byte = 0; byte < nBytes; byte++) {
            /* Bring the next byte into the remainder. */
            uint32 reflectedData = reflectInData(*message);
            remainder = xor64(remainder, shift_left64((uint64_split){reflectedData, 0}, 56u));
            //remainder = xor64(remainder, (uint64_split){0x48000000, 0x0});
            message++;

            /* Perform modulo-2 division, a bit at a time. */
            for (bit = 8; bit > 0; bit--) {

                /* Try to divide the current data bit. */
                if (((remainder.high & topbit.high) != 0) || (remainder.low & topbit.low) != 0) {
                    remainder = xor64(shift_left64(remainder, 1u), crc64_Polynomial);
                } else {
                    remainder = shift_left64(remainder, 1u);
                }
            }
        }
    }

    remainder = xor64(reflectResult_64(remainder), crc_64_Xor);

    return (uint64_t)remainder.high << 32 | (uint64_t)remainder.low;
}

int soft_crc_calc(u32 algo, u64 init_value, u64 buf, u32 len, u64 *crc)
{
    switch (algo) {
        case CRC8:
            *crc = Crc_CalculateCRC8((uint8_t *)(uintptr_t)buf, len, init_value);
            break;
        case CRC8_H2F:
            *crc = Crc_CalculateCRC8H2F((uint8_t *)(uintptr_t)buf, len, init_value);
            break;
        case CRC16:
            *crc = calculateCRC16((uint8_t *)(uintptr_t)buf, len, init_value);
            break;
        case CRC16_ARC:
            *crc = calculateCRC16ARC((uint8_t *)(uintptr_t)buf, len, init_value);
            break;
        case CRC32:
            *crc = calculateCRC32((uint8_t *)(uintptr_t)buf, len, init_value);
            break;
        case CRC32_P4:
            *crc = calculateCRC32P4((uint8_t *)(uintptr_t)buf, len, init_value);
            break;
        case CRC64:
            *crc = calculateCRC64((uint8_t *)(uintptr_t)buf, len, init_value);
            break;
        default:
            printf("soft crc algo error\n");
            return -1;
    }
    return 0;
}
