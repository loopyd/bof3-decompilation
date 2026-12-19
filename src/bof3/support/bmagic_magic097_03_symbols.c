#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(installWorkTransform, 0x801ef510);
WEAK_SYMBOL_AT(dispatchLocalHandlers, 0x801eec04);
WEAK_SYMBOL_AT(decrementSeedRandom, 0x801ef114);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(stateClaimEligibleSlots, 0x801eec5c);
WEAK_SYMBOL_AT(stateSubmitActorEffect, 0x801ef1a4);
WEAK_SYMBOL_AT(stateSubmitActorRecord, 0x801ef324);
WEAK_SYMBOL_AT(renderJitteredQuadBand, 0x801efe04);
WEAK_SYMBOL_AT(renderScaledLineCounted, 0x801f0568);
WEAK_SYMBOL_AT(scratchpadAngleState, 0x1f800004);
WEAK_SYMBOL_AT(scratchpadCentreYState, 0x1f80000c);
WEAK_SYMBOL_AT(scratchpadEdgeYState, 0x1f800016);
WEAK_SYMBOL_AT(scratchpadEdgeZState, 0x1f800018);
WEAK_SYMBOL_AT(scratchpadMidYState, 0x1f80001e);
WEAK_SYMBOL_AT(scratchpadBandYState, 0x1f800026);
WEAK_SYMBOL_AT(scratchpadFarYState, 0x1f80002e);
