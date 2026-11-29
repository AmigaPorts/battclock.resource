/* SPDX-License-Identifier: MPL-2.0 */
// HPET 1.0a, sections 2.3 and 2.4.
#include "hpet_counter.h"

#define HPET_CONFIG 0x010
#define HPET_COUNTER 0x0f0
#define HPET_TIMER(n) (0x100 + 0x20 * (n))

static uint32_t littleLong(uint32_t value)
{
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    return __builtin_bswap32(value);
#else
    return value;
#endif
}

static uint32_t readRegister(const struct HpetCounter* hpet, unsigned offset)
{
    uint32_t value;

#ifdef __mc68000__
    // HPET requires a full 32-bit access, including when testing a single bit.
    // A memory BTST reads only a byte and is not a valid register transaction.
    __asm__ volatile("move.l %1,%0" : "=d"(value) : "m"(hpet->registers[offset / 4]));
#else
    value = hpet->registers[offset / 4];
#endif

    return littleLong(value);
}

int openHpetCounter(volatile void* address, uint32_t size, struct HpetCounter* hpet)
{
    uintptr_t base = (uintptr_t)address;

    if (!hpet || !base || (base & 1023) || size < 0x100 || size - 1 > UINTPTR_MAX - base) {
        return -1;
    }

    struct HpetCounter result = {.registers = address};
    uint32_t capabilities = readRegister(&result, 0);
    result.period = readRegister(&result, 4);
    unsigned comparator_count = ((capabilities >> 8) & 31) + 1;

    if (!(capabilities & 255) || capabilities == UINT32_MAX || !(capabilities & (1u << 13)) || !result.period ||
        result.period > 100000000 || size < HPET_TIMER(comparator_count) || !(readRegister(&result, HPET_CONFIG) & 1)) {
        return -1;
    }

    *hpet = result;
    return 0;
}

uint64_t readHpetCounter(const struct HpetCounter* hpet)
{
    uint32_t high, low, next_high;

    do {
        high = readRegister(hpet, HPET_COUNTER + 4);
        low = readRegister(hpet, HPET_COUNTER);
        next_high = readRegister(hpet, HPET_COUNTER + 4);
    } while (high != next_high);
    return ((uint64_t)high << 32) | low;
}
