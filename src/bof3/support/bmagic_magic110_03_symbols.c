#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(renderWorkObjectMatrix, 0x801ef998);
WEAK_SYMBOL_AT(statePoolPointerHalfwords, 0x801eec94);
WEAK_SYMBOL_AT(checkQueueCountAdvance, 0x801eee68);
WEAK_SYMBOL_AT(stateFillScreenClaim, 0x801eef80);
WEAK_SYMBOL_AT(stateFillScreenCountdown, 0x801ef068);
WEAK_SYMBOL_AT(stateRandomNearRelease, 0x801ef740);
