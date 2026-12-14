#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(dispatchSceneHandler, 0x801c1df0);
WEAK_SYMBOL_AT(renderRecordFlashSprite, 0x801f7a24);
WEAK_SYMBOL_AT(setFlag20Mode, 0x801fd48c);
WEAK_SYMBOL_AT(requestFlagPairMode, 0x801fe0a4);
WEAK_SYMBOL_AT(clearIndexedField, 0x801fe1b0);
WEAK_SYMBOL_AT(submitBlackQuad, 0x801f71c0);
