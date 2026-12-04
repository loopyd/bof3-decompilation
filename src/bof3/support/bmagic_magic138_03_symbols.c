#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotBytes, 0x801e5988);
WEAK_SYMBOL_AT(stateSpawnSlotSequence, 0x801eed60);
WEAK_SYMBOL_AT(stateAdvanceSpawnSlot, 0x801ef3a0);
WEAK_SYMBOL_AT(stateAdvanceReportsDone, 0x801ef6a4);
