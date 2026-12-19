#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(dispatchLocalHandlers, 0x801eec04);
WEAK_SYMBOL_AT(stateActivateEffectSlot, 0x801eec5c);
WEAK_SYMBOL_AT(stateFrameDispatchDraw, 0x801eeeac);
WEAK_SYMBOL_AT(stateAdvancePositionAngle, 0x801ef03c);
WEAK_SYMBOL_AT(stateRampStepCount, 0x801ef218);
WEAK_SYMBOL_AT(stateRampWidthAdvance, 0x801ef268);
WEAK_SYMBOL_AT(stateFadeShadeCountdown, 0x801ef35c);
WEAK_SYMBOL_AT(renderDashesPerpendicularMirrored, 0x801f0198);
WEAK_SYMBOL_AT(scratchpadTypeFlagsTable, 0x1f800000);
