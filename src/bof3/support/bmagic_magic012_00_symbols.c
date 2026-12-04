#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotBytes, 0x801e5988);
WEAK_SYMBOL_AT(dispatchWorkByte1Handler, 0x801eec04);
WEAK_SYMBOL_AT(resourceClaimBattlerSlots, 0x801eec5c);
WEAK_SYMBOL_AT(stateCountdownMoveAdvance, 0x801ef080);
WEAK_SYMBOL_AT(stateHalveBattlerValue, 0x801eeeac);
