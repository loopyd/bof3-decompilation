#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(advanceSubstepAtThreshold, 0x801ef0e8);
WEAK_SYMBOL_AT(forwardBattleIdleFlag, 0x801eeea8);
WEAK_SYMBOL_AT(stateInitWorkPool, 0x801eec70);
WEAK_SYMBOL_AT(incrementCallAdvance, 0x801eedf8);
WEAK_SYMBOL_AT(stateSeedDeltaAdvance, 0x801eefdc);
WEAK_SYMBOL_AT(decrementReleaseSlot, 0x801ef138);
WEAK_SYMBOL_AT(renderScaledGridCells, 0x801ef1b0);
WEAK_SYMBOL_AT(renderRingQuadBand, 0x801ef4c4);
WEAK_SYMBOL_AT(slotTintSeedTable, 0x801efa90);
