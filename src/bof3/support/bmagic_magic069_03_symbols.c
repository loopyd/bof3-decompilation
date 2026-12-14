#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(decrementGlobalStateFlush, 0x801efa50);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(setupActionSlotsBands, 0x801eec5c);
WEAK_SYMBOL_AT(dispatchDrawArcCross, 0x801eeed4);
WEAK_SYMBOL_AT(stateCountdownSubtractCall, 0x801ef0c4);
WEAK_SYMBOL_AT(stateCountdownQueueOrdinal, 0x801ef15c);
WEAK_SYMBOL_AT(dispatchDrawArc, 0x801ef30c);
WEAK_SYMBOL_AT(decrementCounterRecordSubmit, 0x801ef834);
WEAK_SYMBOL_AT(renderGreyQuadRamp, 0x801ef9c4);
WEAK_SYMBOL_AT(renderStarTriangles, 0x801efc00);
