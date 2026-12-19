#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(setupRecordPoolSeed, 0x801eece4);
WEAK_SYMBOL_AT(stateShrinkRadiusAdvance, 0x801ef16c);
WEAK_SYMBOL_AT(stateRampSizesCountdown, 0x801ef29c);
WEAK_SYMBOL_AT(scratchpadTypeFlagsTable, 0x1f800000);
WEAK_SYMBOL_AT(scratchpadAngleState, 0x1f800004);
