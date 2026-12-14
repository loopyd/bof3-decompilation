#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(forwardBattleRaiseHelper, 0x800c1aec);
WEAK_SYMBOL_AT(switchOwnerSequence, 0x800c1a08);
