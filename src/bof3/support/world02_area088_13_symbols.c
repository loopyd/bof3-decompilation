#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(appendRenderPrim, 0x8014e5a0);
WEAK_SYMBOL_AT(rearmWorkRamp, 0x801f3e04);
WEAK_SYMBOL_AT(retreatWorkRamp, 0x801f3ec4);
WEAK_SYMBOL_AT(advanceWorkRamp, 0x801f3d88);
WEAK_SYMBOL_AT(emitSemiTransparentSprite, 0x801f453c);
WEAK_SYMBOL_AT(advanceTimedBufferCue, 0x801f2ce4);
WEAK_SYMBOL_AT(selectPositionRequest, 0x801f3798);
WEAK_SYMBOL_AT(seedSlot2Kind3Record, 0x801f5d00);
