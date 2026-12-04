#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(forwardBattleIdleFlag, 0x801ef064);
WEAK_SYMBOL_AT(dispatchStageTickSlots, 0x801eec04);
WEAK_SYMBOL_AT(setupActionSlotPool, 0x801eedac);
WEAK_SYMBOL_AT(stateRandomReseedStage, 0x801ef14c);
WEAK_SYMBOL_AT(reserveClearFlagSlot, 0x801efca0);
