#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(renderPerSteppingTexels, 0x801ef818);
WEAK_SYMBOL_AT(renderJitteredScreenFan, 0x801f01d0);
WEAK_SYMBOL_AT(dispatchWorkSubstep, 0x801eeee0);
