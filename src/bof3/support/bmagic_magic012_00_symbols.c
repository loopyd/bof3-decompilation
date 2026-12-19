#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(dispatchLocalHandlers, 0x801eec04);
WEAK_SYMBOL_AT(resourceClaimBattlerSlots, 0x801eec5c);
WEAK_SYMBOL_AT(stateCountdownMoveAdvance, 0x801ef080);
WEAK_SYMBOL_AT(stateHalveBattlerValue, 0x801eeeac);
WEAK_SYMBOL_AT(scratchpadTypeFlagsTable, 0x1f800000);
WEAK_SYMBOL_AT(scratchpadAngleState, 0x1f800004);
WEAK_SYMBOL_AT(scratchpadWidthState, 0x1f800008);
