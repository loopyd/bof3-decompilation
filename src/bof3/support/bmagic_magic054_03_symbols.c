#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stateCountdownRaiseFlag, 0x801ef0ec);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(queueBattlerRecordSlots, 0x801eec98);
WEAK_SYMBOL_AT(brakeMotionUntilRest, 0x801ef3a4);
WEAK_SYMBOL_AT(accelerateMotionToSpeed, 0x801ef4a8);
WEAK_SYMBOL_AT(clearFlagOnReady, 0x801ef534);
