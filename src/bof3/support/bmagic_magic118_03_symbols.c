#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(forwardBattleIdleFlag, 0x801eef0c);
WEAK_SYMBOL_AT(dispatchDrawStage, 0x801eec18);
WEAK_SYMBOL_AT(stateCounterRaiseAdvance, 0x801eee20);
WEAK_SYMBOL_AT(dispatchTextureBand, 0x801eef6c);
WEAK_SYMBOL_AT(decrementTintAccumulateStep, 0x801ef108);
WEAK_SYMBOL_AT(renderRingTextureBand, 0x801ef194);

/* dispatchTextureBand indexes three code pointers with work byte 1. */
WEAK_SYMBOL_AT(workStepHandlers, 0x801efcd4);
