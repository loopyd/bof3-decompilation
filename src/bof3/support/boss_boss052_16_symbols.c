#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(dispatchCopiedHandlers, 0x800c1d98);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(publishBattleWorkPointer, 0x800c1d14);
WEAK_SYMBOL_AT(installFlaggedIndexedStep, 0x800c1854);
WEAK_SYMBOL_AT(advanceFlaggedCue, 0x800c1e7c);
WEAK_SYMBOL_AT(markRecordResetPhase, 0x800c18fc);
WEAK_SYMBOL_AT(stateDispatchTable, 0x800c1f3c);
