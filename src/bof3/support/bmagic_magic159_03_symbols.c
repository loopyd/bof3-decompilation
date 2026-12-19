#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(dispatchWorkState, 0x801eec04);
WEAK_SYMBOL_AT(advanceAfterThreshold, 0x801eefc4);
WEAK_SYMBOL_AT(tickPairedCounters, 0x801eef58);
WEAK_SYMBOL_AT(stepLinkedCountdown, 0x801ef014);
WEAK_SYMBOL_AT(copyPositionOnTimeout, 0x801eeec8);
WEAK_SYMBOL_AT(updateBattleWorkPass, 0x800af764);
