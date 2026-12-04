#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(findPendingWorldRecord, 0x801a7ad8);
WEAK_SYMBOL_AT(dispatchSceneHandler, 0x801c1df0);
WEAK_SYMBOL_AT(runSceneHandler, 0x801c1e3c);
