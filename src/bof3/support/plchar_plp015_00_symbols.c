#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(chooseScanSignChosen, 0x801ce448);
WEAK_SYMBOL_AT(adjustEvenSequenceCue, 0x801cf37c);
WEAK_SYMBOL_AT(requestRouteResource, 0x801ce628);
WEAK_SYMBOL_AT(checkProjectedMapCode, 0x801ceff8);
WEAK_SYMBOL_AT(clearFreeRowState, 0x801cf494);
WEAK_SYMBOL_AT(pickNearerRouteSign, 0x801cf544);

/* This span contains 7 local function pointers. */
WEAK_SYMBOL_AT(routeGroupHandlers, 0x801cfbc4);
