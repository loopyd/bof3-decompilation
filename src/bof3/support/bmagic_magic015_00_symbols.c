#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(forwardBattleRaiseHelper, 0x801ef200);
WEAK_SYMBOL_AT(setupCopyRecordSlots, 0x801eed0c);
WEAK_SYMBOL_AT(setupActionSlotGroup, 0x801ef2b4);
WEAK_SYMBOL_AT(setupActionSlotSeed, 0x801ef6b0);
WEAK_SYMBOL_AT(dispatchWorkStepsProject, 0x801eff1c);
WEAK_SYMBOL_AT(dispatchStepDrawFan, 0x801f0334);
WEAK_SYMBOL_AT(stateRampGateAdvance, 0x801f0e54);
WEAK_SYMBOL_AT(clearLinkedFlagAdvance, 0x801ef93c);
