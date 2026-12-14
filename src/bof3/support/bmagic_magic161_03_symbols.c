#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(lookupParticipantCountdown, 0x800aff98);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
