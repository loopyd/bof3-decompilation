#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stateRampPairPublish, 0x801ef990);
WEAK_SYMBOL_AT(stateCopyTripletClear, 0x801f0320);
WEAK_SYMBOL_AT(advanceSubstepAtThreshold, 0x801f038c);
WEAK_SYMBOL_AT(stateRaiseFlagInvoke, 0x801eefb4);
WEAK_SYMBOL_AT(dispatchActiveSlots, 0x801eec04);
WEAK_SYMBOL_AT(stateRampSubmitEffect, 0x801ef1f0);
WEAK_SYMBOL_AT(stateSubmitClearSlots, 0x801ef388);
