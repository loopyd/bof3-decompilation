#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(accumulateEnemyRearm, 0x800c1940);
WEAK_SYMBOL_AT(installIndexedStep, 0x800c18a4);
WEAK_SYMBOL_AT(seedSubstepTimer, 0x800c1a04);
WEAK_SYMBOL_AT(selectorCaseTargets, 0x800c1804);
WEAK_SYMBOL_AT(stateStepDataTable, 0x800c2720);
