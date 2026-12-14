#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(advanceTimedPairCue, 0x801eee24);
WEAK_SYMBOL_AT(callWithShiftedOffsets, 0x801ef2c0);
