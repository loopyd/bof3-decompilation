#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(appendRenderPrim, 0x8014e5a0);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(dispatchLocalHandlers, 0x801eec04);
WEAK_SYMBOL_AT(stateSeedWorkPosition, 0x801eec5c);
WEAK_SYMBOL_AT(stateClampedRampCycle, 0x801ef078);
WEAK_SYMBOL_AT(renderRingQuadSweep, 0x801ef710);
WEAK_SYMBOL_AT(raiseBattlerStatusFlag, 0x800a9610);
WEAK_SYMBOL_AT(submitPositionEffect, 0x8019651c);
