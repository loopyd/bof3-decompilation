#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stateCountdownExpireAdvance, 0x801f1318);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);

/* Dispatches on work byte 2 and tests bytes 0 and 2 before further calls. */
WEAK_SYMBOL_AT(dispatchStepGatedCalls, 0x801efe00);
WEAK_SYMBOL_AT(dispatchWorkPhase, 0x801eee38);
WEAK_SYMBOL_AT(advanceDoubleTick, 0x801eff44);
