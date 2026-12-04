#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(forwardBattleIdleFlag, 0x801eeff4);
WEAK_SYMBOL_AT(submitRecordPublishSlot, 0x801eec80);
WEAK_SYMBOL_AT(decrementCounterRecordAdvance, 0x801eeeb0);
WEAK_SYMBOL_AT(stateOrbitSlotsAdvance, 0x801ef27c);
WEAK_SYMBOL_AT(stateWaitReadyAdvance, 0x801ef7a4);
