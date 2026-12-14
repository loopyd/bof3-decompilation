#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(resourceSeedActingSlot, 0x801eec98);
WEAK_SYMBOL_AT(resourceClaimChildSlots, 0x801eef08);
WEAK_SYMBOL_AT(stateRaiseFlagInvoke, 0x801ef09c);
