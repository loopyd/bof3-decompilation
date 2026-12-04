#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(installWorkTransform, 0x801ef510);
WEAK_SYMBOL_AT(dispatchWorkByte1Inline, 0x801eec04);
WEAK_SYMBOL_AT(decrementSeedRandom, 0x801ef114);
WEAK_SYMBOL_AT(clearQueuedSlotBytes, 0x801e5988);
WEAK_SYMBOL_AT(stateClaimEligibleSlots, 0x801eec5c);
WEAK_SYMBOL_AT(stateSubmitActorEffect, 0x801ef1a4);
WEAK_SYMBOL_AT(stateSubmitActorRecord, 0x801ef324);
WEAK_SYMBOL_AT(renderJitteredQuadBand, 0x801efe04);
WEAK_SYMBOL_AT(renderScaledLineCounted, 0x801f0568);
