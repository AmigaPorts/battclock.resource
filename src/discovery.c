/* SPDX-License-Identifier: MPL-2.0 */
#include "discovery.h"
#define __NOLIBBASE__
#include <proto/devicetree.h>
#include "devicetree_address.h"

static BOOL matches(APTR DeviceTreeBase, APTR key, const char* property_name, const char* expected)
{
    APTR property = DT_FindProperty(key, (CONST_STRPTR)property_name);

    if (!property) {
        return FALSE;
    }

    ULONG length = DT_GetPropLen(property);
    const UBYTE* data = DT_GetPropValue(property);

    if (!data) {
        return FALSE;
    }

    BOOL found = FALSE;

    for (ULONG offset = 0; offset < length;) {
        ULONG first = offset, i = 0;

        while (offset < length && data[offset]) {
            ++offset;
        }

        if (offset == length) {
            return FALSE;
        }

        while (i < offset - first && expected[i] && expected[i] == data[first + i]) {
            ++i;
        }

        if (i == offset - first && !expected[i]) {
            found = TRUE;
        }

        ++offset;
    }

    return found;
}

BOOL discoverClock(APTR DeviceTreeBase, struct Rtc* base)
{
    if (!DeviceTreeBase) {
        return FALSE;
    }

    APTR root = DT_OpenKey((CONST_STRPTR) "/");

    if (!root) {
        return FALSE;
    }

    BOOL found = FALSE, fadt = FALSE;
    APTR key = NULL;

    while ((key = dtFindCompatible(DeviceTreeBase, root, key, "acpi,device"))) {
        if (DT_FindProperty(key, (CONST_STRPTR) "acpi,alias")) {
            continue;
        }

        if (!matches(DeviceTreeBase, key, "acpi,hid", "PNP0B00") &&
            !matches(DeviceTreeBase, key, "acpi,cid", "PNP0B00")) {
            continue;
        }

        ULONG address, size;

        if (base->registers || !dtGetRegister(DeviceTreeBase, key, 0, &address, &size) || size < 2) {
            goto done;
        }

        base->registers = (volatile UBYTE*)(uintptr_t)address;
    }

    if (!base->registers) {
        goto done;
    }

    key = NULL;

    while ((key = dtFindCompatible(DeviceTreeBase, root, key, "acpi,table"))) {
        if (!matches(DeviceTreeBase, key, "acpi,signature", "FACP")) {
            continue;
        }

        APTR property = DT_FindProperty(key, (CONST_STRPTR) "acpi,table");

        if (fadt || !property) {
            goto done;
        }

        const UBYTE* bytes = DT_GetPropValue(property);
        ULONG size = DT_GetPropLen(property);

        if (!bytes || size < 116 || bytes[108] >= 128 || (bytes[108] && bytes[108] < 14)) {
            goto done;
        }

        // Firmware can explicitly report that the CMOS RTC is absent.
        if ((bytes[109] & 32) || (bytes[114] & 16)) {
            goto done;
        }
        base->century = bytes[108];
        fadt = TRUE;
    }

    if (!fadt) {
        goto done;
    }

    ULONG address, size;
    key = dtFindCompatible(DeviceTreeBase, root, NULL, "intel,ce4100-hpet");

    if (!key || !dtGetRegister(DeviceTreeBase, key, 0, &address, &size) ||
        openHpetCounter((volatile void*)(uintptr_t)address, size, &base->clock)) {
        goto done;
    }

    // Only sample the running counter; do not allocate/program a comparator.
    // This avoids depending on timer.device before it reads the battery clock.
    base->timeout = UINT64_C(100000000000000) / base->clock.period;
    found = base->timeout != 0;

done:
    DT_CloseKey(root);

    return found;
}
