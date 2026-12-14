#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(workStepHandlerTable, 0x801f0a10);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(dispatchLocalHandlers, 0x801eec04);
WEAK_SYMBOL_AT(resourceReserveActionSlots, 0x801eec5c);
WEAK_SYMBOL_AT(stateHeadingTurnAdvance, 0x801ef138);
WEAK_SYMBOL_AT(stateCountdownReleaseQueued, 0x801ef478);
WEAK_SYMBOL_AT(renderBandQuadTurn, 0x801ef4e0);
