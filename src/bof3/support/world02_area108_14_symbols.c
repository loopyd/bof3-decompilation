#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(renderFullscreenColorTile, 0x801f3ba0);
WEAK_SYMBOL_AT(renderGouraudFanTriangles, 0x801f3d90);
WEAK_SYMBOL_AT(initWorkEntry, 0x801f2f1c);
