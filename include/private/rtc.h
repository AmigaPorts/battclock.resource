/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include <stdint.h>
#include "hpet_counter.h"

struct Rtc {
    volatile uint8_t* registers;
    struct HpetCounter clock;
    uint64_t timeout;
    uint8_t century;
};

// Caller serializes complete operations; neither function changes IRQ routing.
// The RTC index keeps the existing enabled NMI policy (its high bit is zero).
int readClock(struct Rtc* rtc, uint32_t* seconds);
int writeClock(struct Rtc* rtc, uint32_t seconds);
