/* SPDX-License-Identifier: MPL-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "calendar.h"

// Independent Gregorian expectations calculated with Python datetime.
static const struct {
    uint32_t seconds;
    unsigned year, month, day, hour, minute, second, weekday;
} dates[] = {
    {0u, 1978, 1, 1, 0, 0, 0, 1},
    {43200u, 1978, 1, 1, 12, 0, 0, 1},
    {86399u, 1978, 1, 1, 23, 59, 59, 1},
    {31535999u, 1978, 12, 31, 23, 59, 59, 1},
    {68173323u, 1980, 2, 29, 1, 2, 3, 6},
    {694223999u, 1999, 12, 31, 23, 59, 59, 6},
    {699366896u, 2000, 2, 29, 12, 34, 56, 3},
    {699408000u, 2000, 3, 1, 0, 0, 0, 4},
    {1538696080u, 2026, 10, 4, 23, 34, 40, 1},
    {3849983999u, 2099, 12, 31, 23, 59, 59, 5},
    {3855081599u, 2100, 2, 28, 23, 59, 59, 1},
    {3855081600u, 2100, 3, 1, 0, 0, 0, 2},
    {4294967295u, 2114, 2, 7, 6, 28, 15, 4},
};

static unsigned format(unsigned value, unsigned mode)
{
    return mode & 4 ? value : (value / 10) * 16 + value % 10;
}

int main(void)
{
    for (unsigned mode = 0; mode <= 6; mode += 2) {
        for (unsigned i = 0; i < sizeof(dates) / sizeof(dates[0]); ++i) {
            uint8_t expected[9] = {format(dates[i].second, mode), format(dates[i].minute, mode), 0,
                format(dates[i].day, mode), format(dates[i].month, mode), format(dates[i].year % 100, mode), mode, 0x80,
                format(dates[i].year / 100, mode)};
            unsigned hour = dates[i].hour;
            expected[2] =
                mode & 2 ? format(hour, mode) : format(hour % 12 ? hour % 12 : 12, mode) | (hour >= 12 ? 0x80 : 0);
            uint32_t seconds = 0;
            assert(!decodeClock(expected, &seconds) && seconds == dates[i].seconds);
            uint8_t actual[9], week;
            encodeClock(dates[i].seconds, mode, actual, &week);
            assert(!memcmp(actual, expected, sizeof(actual)) && week == format(dates[i].weekday, mode));
        }
    }
    const uint8_t valid[] = {0, 0, 0, 0x29, 2, 0, 2, 0x80, 0x20}; // 2000 leap day.
    const uint8_t invalid[][2] = {{0, 0x60}, {0, 0x1a}, {1, 0x60}, {2, 0x24}, {2, 0x80}, {3, 0}, {3, 0x30}, {4, 0},
        {4, 0x13}, {5, 0x9a}, {6, 0x82}, {7, 0}, {8, 0x21}, {8, 0xff}, {8, 0x19}};
    for (unsigned i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        uint8_t data[9];
        memcpy(data, valid, sizeof(data));
        data[invalid[i][0]] = invalid[i][1];
        uint32_t seconds = 0x12345678;
        assert(decodeClock(data, &seconds) == -2 && seconds == 0x12345678);
    }
    uint8_t data[9], week;
    uint32_t seconds;
    encodeClock(UINT32_MAX, 6, data, &week);
    ++data[0];
    assert(decodeClock(data, &seconds) == -2); // Outside the unsigned public range.
    encodeClock(0, 0, data, &week);
    data[2] = 0;
    assert(decodeClock(data, &seconds) == -2);
    data[2] = 0x13;
    assert(decodeClock(data, &seconds) == -2);
    puts("PASS: RTC epoch, leap centuries, full unsigned range, formats and invalid dates");
    return 0;
}
