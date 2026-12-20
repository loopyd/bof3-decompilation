#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stampPrimitiveHeader, 0x8017aa94);
WEAK_SYMBOL_AT(dispatchSceneHandler, 0x801c1df0);
WEAK_SYMBOL_AT(appendRenderPrim, 0x8014e5a0);
WEAK_SYMBOL_AT(stepTimedWorkEffect, 0x801f6ea4);
