#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(dispatchWorkStep, 0x801eec10);
WEAK_SYMBOL_AT(forwardBattleIdleFlag, 0x801eedf8);
WEAK_SYMBOL_AT(stateSeedActionSlots, 0x801eec70);
WEAK_SYMBOL_AT(stateSeedWorkMotion, 0x801eef3c);
WEAK_SYMBOL_AT(stateBattlerPhaseRamp, 0x801ef0d8);
WEAK_SYMBOL_AT(stateAwaitTurnAdvance, 0x801ef1dc);
WEAK_SYMBOL_AT(stateFadeReleaseSlot, 0x801ef358);
WEAK_SYMBOL_AT(renderInnerPulsingBand, 0x801ef9d4);

/* Dispatches on work byte 2 and tests bytes 0 and 2 before further calls. */
WEAK_SYMBOL_AT(dispatchStepGatedCalls, 0x801eee9c);
WEAK_SYMBOL_AT(scratchpadAngleState, 0x1f800004);
WEAK_SYMBOL_AT(scratchpadExtentState, 0x1f800006);
WEAK_SYMBOL_AT(scratchpadWidthState, 0x1f800008);
WEAK_SYMBOL_AT(scratchpadCentreXState, 0x1f80000a);
WEAK_SYMBOL_AT(scratchpadMidYState, 0x1f80001e);
WEAK_SYMBOL_AT(scratchpadFarXState, 0x1f80002c);
WEAK_SYMBOL_AT(scratchpadFarYState, 0x1f80002e);
WEAK_SYMBOL_AT(raiseBattlerStatusFlag, 0x800a9610);
