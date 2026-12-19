#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(setFlagsUnlessMarked, 0x800c1af8);
WEAK_SYMBOL_AT(selectBattleModeTuple, 0x800c1db0);
WEAK_SYMBOL_AT(battleActionModeState, 0x80146375);
WEAK_SYMBOL_AT(updateOwnerRecord, 0x8015c264);
