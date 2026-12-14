#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(dispatchLocalHandlers, 0x801eec04);
WEAK_SYMBOL_AT(stateSeedQueuedSlot, 0x801eec5c);
WEAK_SYMBOL_AT(incrementPairAdvance, 0x801eeea0);

/* Dispatches on work byte 1 and tests byte 0 before further calls. */
WEAK_SYMBOL_AT(dispatchActiveCalls, 0x801eeda0);
