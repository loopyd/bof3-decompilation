#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(callAdvanceSet, 0x800c1fa4);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(raiseBattleFlagReset, 0x800c1ae8);
WEAK_SYMBOL_AT(seedIndexedMotion, 0x800c18fc);
