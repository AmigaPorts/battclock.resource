/* SPDX-License-Identifier: MPL-2.0 */
// Native PC RTC driver using only guest device-tree descriptions and Amiga APIs.
#include <stddef.h>
#include <exec/execbase.h>
#include <exec/libraries.h>
#include <exec/resident.h>
#define __NOLIBBASE__
#define EXEC_BASE_NAME (*(struct ExecBase**)4UL)
#include <proto/exec.h>
#include "discovery.h"

LONG __attribute__((used, section(".text.entry"))) doNotExecute(void)
{
    return -1;
}

extern const UBYTE rom_end;
struct BattClockBase {
    struct Library resource;
    struct Node init_node;
    struct Rtc rtc;
};

static APTR resourceInit(ULONG seglist asm("a0"), struct ExecBase* exec_base asm("a6"));

static const char init_name[] = "PC battclock.resource initialization";
static const char resource_name[] = LIBRARY_NAME;
static const char resource_id[] = VERSION_STRING;

const struct Resident battclockResident
    __attribute__((used)) = {RTC_MATCHWORD, (struct Resident*)&battclockResident, (APTR)&rom_end, RTF_COLDSTART,
        LIBRARY_VERSION, NT_RESOURCE, 70, (APTR)resource_name, (APTR)resource_id, (APTR)resourceInit};

static void resetBattClock(struct BattClockBase* base asm("a6"))
{
    Disable();
    writeClock(&base->rtc, 0);
    Enable();
}

static ULONG readBattClock(struct BattClockBase* base asm("a6"))
{
    ULONG seconds = 0;

    Disable();
    LONG result = readClock(&base->rtc, &seconds);

    if (result == -2) {
        writeClock(&base->rtc, 0);
    }

    Enable();

    return result ? 0 : seconds;
}

static void writeBattClock(ULONG seconds asm("d0"), struct BattClockBase* base asm("a6"))
{
    Disable();
    writeClock(&base->rtc, seconds);
    Enable();
}

static const APTR function_table[] = {(APTR)resetBattClock, (APTR)readBattClock, (APTR)writeBattClock, (APTR)-1};

static APTR resourceInit(ULONG seglist asm("a0"), struct ExecBase* exec_base asm("a6"))
{
    (void)seglist;
    (void)exec_base;

    Forbid();
    struct BattClockBase* base = NULL;
    struct Node* initialized = OpenResource(init_name);

    if (initialized) {
        base = (void*)((UBYTE*)initialized - offsetof(struct BattClockBase, init_node));
        goto done;
    }

    if (OpenResource(resource_name)) {
        goto done;
    }

    struct Rtc discovered = {0};

    if (!discoverClock(OpenResource("devicetree.resource"), &discovered)) {
        goto done;
    }

    ULONG seconds;

    Disable();
    LONG status = readClock(&discovered, &seconds);
    Enable();

    if (status == -1) {
        goto done;
    }

    base = (struct BattClockBase*)MakeLibrary((APTR)function_table, NULL, NULL, sizeof(*base), 0);

    if (!base) {
        goto done;
    }

    base->rtc = discovered;
    base->resource.lib_Node.ln_Type = NT_RESOURCE;
    base->resource.lib_Node.ln_Name = (char*)resource_name;
    base->resource.lib_Flags = LIBF_SUMUSED | LIBF_CHANGED;
    base->resource.lib_Version = LIBRARY_VERSION;
    base->resource.lib_Revision = LIBRARY_REVISION;
    base->resource.lib_IdString = (STRPTR)resource_id;
    AddResource(base);

    base->init_node.ln_Type = NT_RESOURCE;
    base->init_node.ln_Name = (char*)init_name;
    AddResource(&base->init_node);

done:
    Permit();

    return base;
}
