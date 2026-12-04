#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotBytes, 0x801e5988);
WEAK_SYMBOL_AT(seedClaimSlotRecord, 0x801eed30);
WEAK_SYMBOL_AT(dispatchWorkStepsProject, 0x801ef020);
WEAK_SYMBOL_AT(stateRandomPositionOffset, 0x801ef600);
