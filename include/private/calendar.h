/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include <stdint.h>

// Snapshot: seconds, minutes, hours, day, month, year, status B, status D,
// century. Calendar conversion has no dependency on hardware or Emu68.
int decodeClock(const uint8_t data[9], uint32_t* seconds);
void encodeClock(uint32_t seconds, uint8_t mode, uint8_t data[9], uint8_t* weekday);
