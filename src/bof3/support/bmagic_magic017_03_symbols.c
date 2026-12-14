#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(claimFreeActionSlot, 0x801e590c);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(stateFlagClearSlots, 0x801eefd8);
WEAK_SYMBOL_AT(dispatchWorkStepsProject, 0x801ef058);
WEAK_SYMBOL_AT(decrementCountdownSeedTint, 0x801ef11c);
