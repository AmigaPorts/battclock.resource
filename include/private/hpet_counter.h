/* SPDX-License-Identifier: MPL-2.0 */
#pragma once

#include <stdint.h>

struct HpetCounter {
    volatile uint32_t* registers;
    uint32_t period;
};

int openHpetCounter(volatile void* address, uint32_t size, struct HpetCounter* counter);
uint64_t readHpetCounter(const struct HpetCounter* counter);
