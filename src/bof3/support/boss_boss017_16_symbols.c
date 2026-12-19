#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(accumulateEnemyRearm, 0x800c18e4);
WEAK_SYMBOL_AT(initProgressFlagBit, 0x800c1a04);
WEAK_SYMBOL_AT(workStepPointerTable, 0x800c1a70);
