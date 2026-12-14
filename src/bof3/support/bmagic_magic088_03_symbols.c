#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(dispatchWorkStep, 0x801eec20);
WEAK_SYMBOL_AT(stateRaiseFlagInvoke, 0x801ef300);
WEAK_SYMBOL_AT(renderWorkObjectMatrix, 0x801ef430);
WEAK_SYMBOL_AT(stateCountdownGlobalStep, 0x801ef630);
WEAK_SYMBOL_AT(decrementCountdownAdvanceStep, 0x801ef990);
WEAK_SYMBOL_AT(stateCounterLimitAdvance, 0x801ef9dc);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(stateInitSubmitRecords, 0x801eeca4);
WEAK_SYMBOL_AT(decrementRecordCountersAdvance, 0x801eefa0);
WEAK_SYMBOL_AT(incrementRecordCountersSubmit, 0x801ef0a8);
WEAK_SYMBOL_AT(callDispatchDrawFan, 0x801ef524);
WEAK_SYMBOL_AT(stateCountdownGlobalAdvance, 0x801efa2c);

/* Dispatches on work byte 2 and tests bytes 0 and 2 before further calls. */
WEAK_SYMBOL_AT(dispatchStepGatedCalls, 0x801ef900);
