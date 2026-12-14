#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(stateSideClaimSlots, 0x801eec5c);
WEAK_SYMBOL_AT(stateSeedWorkFields, 0x801eef80);
WEAK_SYMBOL_AT(stateRangeActivateWork, 0x801ef118);
WEAK_SYMBOL_AT(stateFadeTrackQueued, 0x801ef724);
WEAK_SYMBOL_AT(dispatchSubstepSwapBase, 0x801ef40c);
