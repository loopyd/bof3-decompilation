#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(dispatchWorkHandler, 0x801eeff4);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(stateSpawnBattlerRecords, 0x801ef06c);
WEAK_SYMBOL_AT(decrementSubmitSelectedStore, 0x801ef2dc);
WEAK_SYMBOL_AT(stateDecrementRecordCounters, 0x801ef52c);
WEAK_SYMBOL_AT(dispatchWorkState, 0x801eec28);
WEAK_SYMBOL_AT(finishWhenGateClear, 0x801eef50);
