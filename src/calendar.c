/* SPDX-License-Identifier: MPL-2.0 */
#include "calendar.h"

static unsigned leapYear(unsigned year)
{
    return !(year % 4) && ((year % 100) || !(year % 400));
}

static unsigned monthDays(unsigned year, unsigned month)
{
    static const uint8_t days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    return days[month - 1] + (month == 2 && leapYear(year));
}

static unsigned decode(uint8_t value, unsigned binary)
{
    if (binary) {
        return value;
    }

    if ((value & 15) > 9 || (value >> 4) > 9) {
        return 256;
    }

    return (value >> 4) * 10 + (value & 15);
}

static uint8_t encode(unsigned value, unsigned binary)
{
    return binary ? value : ((value / 10) << 4) | (value % 10);
}

int decodeClock(const uint8_t first[9], uint32_t* seconds)
{
    unsigned binary = first[6] & 4;
    unsigned sec = decode(first[0], binary), min = decode(first[1], binary);
    unsigned hour = decode(first[2] & 0x7f, binary);
    unsigned day = decode(first[3], binary), month = decode(first[4], binary);
    unsigned year = decode(first[5], binary), century = decode(first[8], binary);

    if (!(first[7] & 0x80) || (first[6] & 0x80) || sec > 59 || min > 59 || !month || month > 12 || year > 99 ||
        century > 99) {
        return -2;
    }

    if (first[6] & 2) {
        if (hour > 23 || (first[2] & 0x80)) {
            return -2;
        }
    } else {
        if (!hour || hour > 12) {
            return -2;
        }

        hour = hour % 12 + ((first[2] & 0x80) ? 12 : 0);
    }

    year += 100 * century;

    if (year < 1978 || year > 2114 || !day || day > monthDays(year, month)) {
        return -2;
    }

    uint32_t days = day - 1;

    for (unsigned y = 1978; y < year; ++y) {
        days += 365 + leapYear(y);
    }

    for (unsigned m = 1; m < month; ++m) {
        days += monthDays(year, m);
    }

    uint64_t value = (uint64_t)days * 86400 + hour * 3600 + min * 60 + sec;

    if (value > UINT32_MAX) {
        return -2;
    }

    *seconds = value;

    return 0;
}

void encodeClock(uint32_t seconds, uint8_t mode, uint8_t data[9], uint8_t* week)
{
    unsigned sec = seconds % 60, min = seconds / 60 % 60, hour = seconds / 3600 % 24;
    unsigned days = seconds / 86400, weekday = days % 7 + 1; // 1978-01-01 was Sunday.
    unsigned year = 1978, month = 1;

    while (days >= 365 + leapYear(year)) {
        days -= 365 + leapYear(year++);
    }

    while (days >= monthDays(year, month)) {
        days -= monthDays(year, month++);
    }

    unsigned binary = mode & 4;
    uint8_t hour_value = encode(hour, binary);

    if (!(mode & 2)) {
        hour_value = encode(hour % 12 ? hour % 12 : 12, binary) | (hour >= 12 ? 0x80 : 0);
    }

    data[0] = encode(sec, binary);
    data[1] = encode(min, binary);
    data[2] = hour_value;
    data[3] = encode(days + 1, binary);
    data[4] = encode(month, binary);
    data[5] = encode(year % 100, binary);
    data[6] = mode & 0x7f;
    data[7] = 0x80;
    data[8] = encode(year / 100, binary);
    *week = encode(weekday, binary);
}
