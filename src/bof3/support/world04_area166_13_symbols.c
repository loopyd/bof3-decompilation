#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stateAdvanceOnscreenStep, 0x801f2db8);
WEAK_SYMBOL_AT(decrementMinusFfDraw, 0x801f2ef8);
WEAK_SYMBOL_AT(advanceRecordCoordinateWindow, 0x801f2f54);
WEAK_SYMBOL_AT(incrementNonNegativeDraw, 0x801f3064);
WEAK_SYMBOL_AT(stateRouteNextCell, 0x801f2c48);
WEAK_SYMBOL_AT(increasePositionCue, 0x801f35b8);
WEAK_SYMBOL_AT(stateSeedCountdownAdvance, 0x801f3814);
