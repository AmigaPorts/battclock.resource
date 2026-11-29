/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include <exec/types.h>
#include "rtc.h"

// Caller supplies an empty descriptor and uses it only after success.
BOOL discoverClock(APTR DeviceTreeBase, struct Rtc* rtc);
