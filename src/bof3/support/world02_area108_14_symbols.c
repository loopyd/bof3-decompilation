#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(renderFullscreenColorTile, 0x801f3ba0);
WEAK_SYMBOL_AT(renderGouraudFanTriangles, 0x801f3d90);
WEAK_SYMBOL_AT(initWorkEntry, 0x801f2f1c);
WEAK_SYMBOL_AT(seedQuadsAdvanceState, 0x801f2c88);
WEAK_SYMBOL_AT(clearGlobalResetWork, 0x801f2d18);
WEAK_SYMBOL_AT(seedStep10DistanceRecord, 0x801f4dc8);
WEAK_SYMBOL_AT(selectFlaggedWorkIndex, 0x801f4a18);
WEAK_SYMBOL_AT(setPartyWorkMode, 0x801f3b18);
WEAK_SYMBOL_AT(clearFlag28Timed, 0x801f3f34);
WEAK_SYMBOL_AT(seedGatedWorkState, 0x801f3a14);
WEAK_SYMBOL_AT(seedPositionAndHeight, 0x801f36e8);
