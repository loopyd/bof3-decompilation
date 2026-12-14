#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(advanceCountdownCue, 0x800c1ab4);
WEAK_SYMBOL_AT(dispatchWorkSubstep, 0x800c1d7c);
WEAK_SYMBOL_AT(tickHandlerCountdown, 0x800c2030);
WEAK_SYMBOL_AT(testLinkedWork, 0x800c1b40);
WEAK_SYMBOL_AT(publishIndexedWork, 0x800c1ba8);
