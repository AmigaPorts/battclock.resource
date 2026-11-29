/* SPDX-License-Identifier: MPL-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "hpet_counter.h"

static _Alignas(1024) uint32_t registers[256];

static void setRegister(unsigned offset, uint32_t value)
{
    unsigned char* bytes = (unsigned char*)registers + offset;

    for (unsigned i = 0; i < 4; ++i) {
        bytes[i] = value >> (8 * i);
    }
}

int main(void)
{
    struct HpetCounter counter = {0};
    uint32_t before[256];

    setRegister(0, 0x1234a201);
    setRegister(4, 10000000);
    assert(openHpetCounter(registers, sizeof(registers), &counter));
    assert(!counter.registers);

    setRegister(0x10, 1);
    assert(openHpetCounter(registers, 0x15f, &counter));
    assert(!counter.registers);

    setRegister(0xf0, 0x76543210);
    setRegister(0xf4, 0xabcdef01);
    memcpy(before, registers, sizeof(before));

    assert(!openHpetCounter(registers, sizeof(registers), &counter));
    assert(counter.period == 10000000);
    assert(readHpetCounter(&counter) == UINT64_C(0xabcdef0176543210));
    assert(!memcmp(registers, before, sizeof(before)));

    return 0;
}
