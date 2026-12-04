#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotBytes, 0x801e5988);
WEAK_SYMBOL_AT(stateSwapWorkReady, 0x801eed2c);
WEAK_SYMBOL_AT(stateSpawnCountdownAdvance, 0x801eedb0);
WEAK_SYMBOL_AT(renderRecordGouraudQuad, 0x801eee7c);
WEAK_SYMBOL_AT(setupSpawnedRecord, 0x801ef020);
WEAK_SYMBOL_AT(renderPoolRecordSweep, 0x801ef118);
