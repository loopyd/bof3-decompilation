#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stateRaiseFlagInvoke, 0x801eef74);
WEAK_SYMBOL_AT(dispatchWorkState, 0x801eec04);
WEAK_SYMBOL_AT(dispatchSubstepSwapBase, 0x801ef524);
WEAK_SYMBOL_AT(tickGatedCountdown, 0x801ef7a0);
