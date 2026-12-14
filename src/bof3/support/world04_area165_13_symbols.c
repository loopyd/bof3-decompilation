#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stateAdvanceOnscreenStep, 0x801f2db8);
WEAK_SYMBOL_AT(stateAdvanceAt100Draw, 0x801f2ef8);
WEAK_SYMBOL_AT(advanceRecordCoordinateWindow, 0x801f2f54);
WEAK_SYMBOL_AT(stateRewindCueDraw, 0x801f3064);
WEAK_SYMBOL_AT(renderRecordTexturedQuad, 0x801f30d4);
WEAK_SYMBOL_AT(stateAdvanceAfterCount, 0x801f34c8);
WEAK_SYMBOL_AT(stateRouteNextCell, 0x801f2c48);
