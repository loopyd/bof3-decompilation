#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(stateRequestClaimSlot, 0x801eed98);
WEAK_SYMBOL_AT(callBracketedStageRun, 0x801ef08c);
WEAK_SYMBOL_AT(stateSeedRandomizedPose, 0x801ef134);
WEAK_SYMBOL_AT(advanceRandomRetarget, 0x801ef3c4);
