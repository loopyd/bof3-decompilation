#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(renderWorkObjectMatrix, 0x801ef1a0);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(dispatchWorkState, 0x801eec04);
WEAK_SYMBOL_AT(dispatchWorkSubstep, 0x801eee5c);
WEAK_SYMBOL_AT(markBattlerTargetReady, 0x800a9820);
WEAK_SYMBOL_AT(battleFlagsState, 0x801462e8);
