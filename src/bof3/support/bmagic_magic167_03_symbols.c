#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(dispatchWorkByte1Copy, 0x801eec1c);
WEAK_SYMBOL_AT(stateCounterRecordAdvance, 0x801eef38);
WEAK_SYMBOL_AT(stateIncrementStepAdvance, 0x801ef3c0);
WEAK_SYMBOL_AT(stateCountdownGlobalStep, 0x801ef454);
WEAK_SYMBOL_AT(forwardBattleIdleFlag, 0x801ef1c8);
