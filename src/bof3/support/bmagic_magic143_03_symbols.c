#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(installWorkTransform, 0x801ef188);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(dispatchLocalHandlers, 0x801eec04);
WEAK_SYMBOL_AT(queueActionPointerTriplet, 0x801eec5c);
WEAK_SYMBOL_AT(stateRampRaiseBattler, 0x801eef78);
WEAK_SYMBOL_AT(stateCountdownSubmitTarget, 0x801ef054);
