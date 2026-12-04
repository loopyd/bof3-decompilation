#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(incrementStepSetGlobal, 0x801ef29c);
WEAK_SYMBOL_AT(clearQueuedSlotBytes, 0x801e5988);
WEAK_SYMBOL_AT(dispatchWorkByte1Pair, 0x801eec04);
WEAK_SYMBOL_AT(setupActionSlotsBands, 0x801eec5c);
WEAK_SYMBOL_AT(dispatchStepDrawTrail, 0x801eeea0);
WEAK_SYMBOL_AT(stateGrowTrailAdvance, 0x801ef158);
WEAK_SYMBOL_AT(renderClutQuadTrail, 0x801ef324);
WEAK_SYMBOL_AT(renderGouraudQuadTrail, 0x801efba8);
