#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(stateInitWorkPool, 0x801eec70);
WEAK_SYMBOL_AT(callStepDrawPass, 0x801eeeb4);
WEAK_SYMBOL_AT(stateSeedDeltaAdvance, 0x801eef3c);
WEAK_SYMBOL_AT(drawWaitAdvance, 0x801ef05c);
WEAK_SYMBOL_AT(drawCountdownRelease, 0x801ef158);
WEAK_SYMBOL_AT(renderSemiTransQuad, 0x801ef234);
WEAK_SYMBOL_AT(requestResourceSelector, 0x8015d71c);
