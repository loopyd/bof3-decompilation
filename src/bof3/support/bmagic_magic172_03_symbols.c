#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(decrementCountdownInvokeHelper, 0x801ef770);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(dispatchWorkState, 0x801eec04);
WEAK_SYMBOL_AT(dispatchWorkSubstep, 0x801eee7c);
WEAK_SYMBOL_AT(stepPairedCounters, 0x801ef430);
