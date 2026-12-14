#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stateIncrementStepAdvance, 0x801ef5d8);
WEAK_SYMBOL_AT(forwardBattleIdleFlag, 0x801ef278);
WEAK_SYMBOL_AT(dispatchWorkState, 0x801eec14);
WEAK_SYMBOL_AT(dispatchSubstepSwapBase, 0x801ef31c);
WEAK_SYMBOL_AT(clearCounterAndAdvance, 0x801ef578);
