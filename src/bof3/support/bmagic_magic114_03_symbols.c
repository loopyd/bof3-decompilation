#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stateCountdownRaiseFlag, 0x801ef0bc);
WEAK_SYMBOL_AT(callStepDrawEndpoints, 0x801eec44);
WEAK_SYMBOL_AT(stateCountdownSeedSlot, 0x801eef44);
WEAK_SYMBOL_AT(stateSeedQuadMotion, 0x801ef7fc);
WEAK_SYMBOL_AT(statePublishQuadSlots, 0x801ef8c0);
WEAK_SYMBOL_AT(renderTexturedQuadTrail, 0x801f04d4);
