#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(renderWorkObjectMatrix, 0x801ef998);
WEAK_SYMBOL_AT(seedPoolAndCopy, 0x801eec94);
WEAK_SYMBOL_AT(checkQueueCountAdvance, 0x801eee68);
WEAK_SYMBOL_AT(stateFillScreenClaim, 0x801eef80);
WEAK_SYMBOL_AT(stateFillScreenCountdown, 0x801ef068);
WEAK_SYMBOL_AT(stateRandomNearRelease, 0x801ef740);

/* Dispatches on work byte 2 and tests bytes 0 and 2 before further calls. */
WEAK_SYMBOL_AT(dispatchStepGatedCalls, 0x801ef7b4);
