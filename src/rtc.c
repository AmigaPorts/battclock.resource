/* SPDX-License-Identifier: MPL-2.0 */
// Register backend owned by battclock.resource. The caller discovers the
// window/century through firmware and excludes competing index/data users.
#include "rtc.h"
#include "calendar.h"

static uint8_t readRegister(struct Rtc* rtc, uint8_t index)
{
    rtc->registers[0] = index;

    return rtc->registers[1];
}

static void writeRegister(struct Rtc* rtc, uint8_t index, uint8_t value)
{
    rtc->registers[0] = index;
    rtc->registers[1] = value;
}

static void snapshot(struct Rtc* rtc, uint8_t data[9])
{
    static const uint8_t indices[] = {0, 2, 4, 7, 8, 9, 11, 13};

    for (unsigned i = 0; i < sizeof(indices); ++i) {
        data[i] = readRegister(rtc, indices[i]);
    }

    if (rtc->century) {
        data[8] = readRegister(rtc, rtc->century);
    } else {
        // A two-digit clock can represent only one century-wide epoch. Use
        // the Amiga epoch's 1978..2077 window when firmware supplies no century.
        unsigned year = data[6] & 4 ? data[5] : (data[5] >> 4) * 10 + (data[5] & 15);
        data[8] = data[6] & 4 ? (year < 78 ? 20 : 19) : (year < 78 ? 0x20 : 0x19);
    }
}

int readClock(struct Rtc* rtc, uint32_t* seconds)
{
    uint64_t start = readHpetCounter(&rtc->clock);

    do {
        uint8_t first[9], second[9];

        if (readRegister(rtc, 10) & 128) {
            continue;
        }

        snapshot(rtc, first);

        if (readRegister(rtc, 10) & 128) {
            continue;
        }

        snapshot(rtc, second);

        if (readRegister(rtc, 10) & 128) {
            continue;
        }

        unsigned i = 0;

        while (i < 9 && first[i] == second[i]) {
            ++i;
        }

        if (i == 9) {
            return decodeClock(first, seconds);
        }
    } while (readHpetCounter(&rtc->clock) - start < rtc->timeout);

    return -1;
}

int writeClock(struct Rtc* rtc, uint32_t seconds)
{
    uint8_t data[9], weekday;
    uint64_t start = readHpetCounter(&rtc->clock);

    while (readRegister(rtc, 10) & 128) {
        if (readHpetCounter(&rtc->clock) - start >= rtc->timeout) {
            return -1;
        }
    }

    uint8_t mode = readRegister(rtc, 11);
    encodeClock(seconds, mode, data, &weekday);

    if (!rtc->century) {
        unsigned year = mode & 4 ? data[5] : (data[5] >> 4) * 10 + (data[5] & 15);
        uint8_t century = mode & 4 ? (year < 78 ? 20 : 19) : (year < 78 ? 0x20 : 0x19);

        if (data[8] != century) {
            return -2;
        }
    }

    writeRegister(rtc, 11, mode | 128);
    static const uint8_t indices[] = {0, 2, 4, 7, 8, 9};

    for (unsigned i = 0; i < sizeof(indices); ++i) {
        writeRegister(rtc, indices[i], data[i]);
    }

    writeRegister(rtc, 6, weekday);

    if (rtc->century) {
        writeRegister(rtc, rtc->century, data[8]);
    }

    uint8_t actual[9];
    snapshot(rtc, actual);

    int result = 0;

    for (unsigned i = 0; i < 6; ++i) {
        if (actual[i] != data[i]) {
            result = -1;
        }
    }

    if (actual[8] != data[8] || readRegister(rtc, 6) != weekday) {
        result = -1;
    }

    writeRegister(rtc, 10, (readRegister(rtc, 10) & 15) | 0x20);
    writeRegister(rtc, 11, mode & 127);

    return result;
}
