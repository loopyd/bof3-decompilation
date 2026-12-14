#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(chooseScanSignChosen, 0x801ce448);
WEAK_SYMBOL_AT(pickNearerSignChosen, 0x801cf170);
WEAK_SYMBOL_AT(requestRouteResource, 0x801ce628);
WEAK_SYMBOL_AT(claimRecordDistance, 0x801cef14);
WEAK_SYMBOL_AT(checkProjectedMapCode, 0x801ceff8);
WEAK_SYMBOL_AT(selectArrivalRouteReached, 0x801cf23c);
WEAK_SYMBOL_AT(commitProjectedCueSlot, 0x801cf37c);

/* This span contains 7 local function pointers. */
WEAK_SYMBOL_AT(workSlotHandlers, 0x801cffe8);
