#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(forwardBattleRaiseHelper, 0x801ef004);
WEAK_SYMBOL_AT(stateGateCountdownDecrement, 0x801ef2a0);
