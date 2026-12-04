#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(installWorkTransform, 0x801ef520);
WEAK_SYMBOL_AT(stateRaiseFlagInvoke, 0x801eef38);
WEAK_SYMBOL_AT(dispatchWorkByte1Inline, 0x801eec04);
WEAK_SYMBOL_AT(decrementSeedRandom, 0x801ef124);
WEAK_SYMBOL_AT(clearQueuedSlotBytes, 0x801e5988);
WEAK_SYMBOL_AT(stateClaimEligibleSlots, 0x801eec5c);
WEAK_SYMBOL_AT(callDrawRecordPop, 0x801eefc8);
WEAK_SYMBOL_AT(stateSubmitActorRecord, 0x801ef334);
WEAK_SYMBOL_AT(renderJitteredQuadRibbon, 0x801ef5d4);
