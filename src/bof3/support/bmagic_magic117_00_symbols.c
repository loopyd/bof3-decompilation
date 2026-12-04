#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(forwardBattleRaiseHelper, 0x801eefb8);
WEAK_SYMBOL_AT(dispatchWorkByte1Clear, 0x801ef000);
WEAK_SYMBOL_AT(submitStoreEffectClear, 0x801ef06c);
WEAK_SYMBOL_AT(forwardBattleRaiseHelper2, 0x801ef344);
WEAK_SYMBOL_AT(decrementByteRecordCounters, 0x801ef0f8);
WEAK_SYMBOL_AT(incrementCountersSubmitStep, 0x801ef20c);
