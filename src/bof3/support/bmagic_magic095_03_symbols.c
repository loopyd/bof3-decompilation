#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(renderWorkObjectMatrix, 0x801ef14c);
WEAK_SYMBOL_AT(dispatchWorkMatrix, 0x801eec18);
WEAK_SYMBOL_AT(stateCounterSubmitBattler, 0x801eee60);
WEAK_SYMBOL_AT(stateRampInvokeAdvance, 0x801eef64);
WEAK_SYMBOL_AT(stateCountdownDrawAdvance, 0x801eeffc);
WEAK_SYMBOL_AT(stateReleaseSubmitBattler, 0x801ef070);
WEAK_SYMBOL_AT(renderRingParityQuads, 0x801ef1fc);
WEAK_SYMBOL_AT(dispatchCountdownMatrix, 0x801f0018);
WEAK_SYMBOL_AT(stateDrawCountdownRelease, 0x801f00d8);
WEAK_SYMBOL_AT(renderJitterTriangleBands, 0x801f012c);
WEAK_SYMBOL_AT(actionSlotSeedTable, 0x801f062c);
