#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(checkCountdownGlobalStep, 0x801ef1a0);
WEAK_SYMBOL_AT(callAdvanceSet, 0x801ef2a8);
WEAK_SYMBOL_AT(forwardBattleIdleFlag, 0x801eef10);
WEAK_SYMBOL_AT(clearQueuedSlotBytes, 0x801e5988);
WEAK_SYMBOL_AT(dispatchPoolRecordSweep, 0x801eec28);
WEAK_SYMBOL_AT(stateCopyRecordPose, 0x801ef014);
WEAK_SYMBOL_AT(statePoolReserveFade, 0x801ef090);
WEAK_SYMBOL_AT(statePublishBattleWork, 0x801ef250);
WEAK_SYMBOL_AT(dispatchDrawStage, 0x801ef324);
WEAK_SYMBOL_AT(stateSeedDeltaAdvance, 0x801ef3b8);
