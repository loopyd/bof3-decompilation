#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(forwardBattleRaiseHelper, 0x801ef010);
WEAK_SYMBOL_AT(fillScreenTranslucent, 0x801f0bbc);
WEAK_SYMBOL_AT(stateEventClearStep, 0x801ef6ac);
WEAK_SYMBOL_AT(lookupParticipantCountdown, 0x800aff98);
WEAK_SYMBOL_AT(checkBattlerInactiveFlag4000, 0x801db524);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(setupSlotWorkFields, 0x801ef0b8);
WEAK_SYMBOL_AT(callPairRaiseFlag, 0x801ef324);
WEAK_SYMBOL_AT(setupSlotKindRaise, 0x801efad4);
WEAK_SYMBOL_AT(statePlaceClaimClear, 0x801f0018);
WEAK_SYMBOL_AT(addColorTripletReseed, 0x801f0710);
WEAK_SYMBOL_AT(callReadinessForwardRearm, 0x801f07d4);
WEAK_SYMBOL_AT(callReadinessDecrementAdvance, 0x801f0ac8);
WEAK_SYMBOL_AT(stateFillScreenRamp, 0x801f0b44);
WEAK_SYMBOL_AT(dispatchTintFrameSteps, 0x801f0da8);
WEAK_SYMBOL_AT(statePredicateReseedAdvance, 0x801f0864);
