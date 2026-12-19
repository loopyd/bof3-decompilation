#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(decrementRaiseTargetZero2, 0x801eef9c);
WEAK_SYMBOL_AT(renderProjectRecord, 0x801ef728);
WEAK_SYMBOL_AT(renderScaledQuadRing, 0x801ef7e0);
WEAK_SYMBOL_AT(forwardBattleIdleFlag, 0x801ef004);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(dispatchOccupiedRecordStep, 0x801eec10);
WEAK_SYMBOL_AT(setupPoolQueuedSlots, 0x801eed18);
WEAK_SYMBOL_AT(dispatchHandlerRunDraw, 0x801ef0a8);
WEAK_SYMBOL_AT(setupRotatorMotionFields, 0x801ef174);
WEAK_SYMBOL_AT(stateOscillateCountdown, 0x801ef5c0);
WEAK_SYMBOL_AT(stateRampRotatorAdvance, 0x801eff24);
WEAK_SYMBOL_AT(stateRampRotatorRelease, 0x801f0018);
WEAK_SYMBOL_AT(workStepHandlers, 0x801f0548);
