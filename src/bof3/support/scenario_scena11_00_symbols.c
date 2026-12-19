#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(dispatchSceneHandler, 0x801c1df0);
WEAK_SYMBOL_AT(runSceneHandler, 0x801c1e3c);
WEAK_SYMBOL_AT(advanceThresholdCue, 0x801f7200);
WEAK_SYMBOL_AT(scenarioWindowState, 0x80146865);
