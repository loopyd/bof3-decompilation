#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(dispatchWorkByteStep, 0x801eec10);
WEAK_SYMBOL_AT(decrementGlobalInvoke, 0x801ef478);
WEAK_SYMBOL_AT(forwardBattleIdleFlag, 0x801eee74);
WEAK_SYMBOL_AT(stateSlotsHalfwordsSetting, 0x801eec70);
WEAK_SYMBOL_AT(stateWorkFieldsSeed, 0x801eefb4);
WEAK_SYMBOL_AT(stateTintRampAdvance, 0x801ef10c);
WEAK_SYMBOL_AT(stateTintRampRelease, 0x801ef1e0);
WEAK_SYMBOL_AT(dispatchByte2DrawRing, 0x801ef284);
WEAK_SYMBOL_AT(workByteAdvanceDeadline, 0x801ef3dc);
WEAK_SYMBOL_AT(renderFanTrianglesTinted, 0x801ef4d4);
