#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(dispatchWorkByteStep, 0x801eec1c);
WEAK_SYMBOL_AT(clearQueuedSlotBytes, 0x801e5988);
WEAK_SYMBOL_AT(forwardBattleExpiryFlag, 0x801eee30);
WEAK_SYMBOL_AT(callDispatchFlagService, 0x801eeee0);
WEAK_SYMBOL_AT(stateHeaderSelectorParity, 0x801eef84);
WEAK_SYMBOL_AT(callReadyAdvanceHandler, 0x801ef070);
