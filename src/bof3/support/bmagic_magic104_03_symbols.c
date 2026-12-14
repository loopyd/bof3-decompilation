#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stateSeedActionSlots, 0x801eec80);
WEAK_SYMBOL_AT(stateCountdownSeedSlots, 0x801eeec0);
WEAK_SYMBOL_AT(stateGateRaiseFlag, 0x801ef03c);
WEAK_SYMBOL_AT(stateCountWrapAdvance, 0x801ef27c);
WEAK_SYMBOL_AT(dispatchDrawMode, 0x801f020c);

/* Dispatches on work byte 2 and tests bytes 0 and 2 before further calls. */
WEAK_SYMBOL_AT(dispatchStepGatedCalls, 0x801ef0e0);
