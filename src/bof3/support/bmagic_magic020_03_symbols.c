#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(forwardBattleRaiseHelper, 0x801ef350);
WEAK_SYMBOL_AT(claimFreeActionSlot, 0x801e590c);
WEAK_SYMBOL_AT(clearQueuedSlotBytes, 0x801e5988);
WEAK_SYMBOL_AT(setupActionSlotPool, 0x801ef0f8);
WEAK_SYMBOL_AT(clearRecordFlagAdvance, 0x801ef2a8);
WEAK_SYMBOL_AT(stateRangeSeedCountdown, 0x801ef518);
WEAK_SYMBOL_AT(advanceOnHelperReady, 0x801ef608);
WEAK_SYMBOL_AT(dispatchCallbackPair, 0x801efaf4);
