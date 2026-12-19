#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(accumulateEnemyRearm, 0x800c1900);
WEAK_SYMBOL_AT(accumulateEnemyRearm2, 0x800c1c20);

/* Seven branch destinations indexed by the low argument byte. */
WEAK_SYMBOL_AT(selectorCaseTargets, 0x800c1804);
WEAK_SYMBOL_AT(seedBattleAdvanceStep, 0x800c1ce4);
WEAK_SYMBOL_AT(installIndexedStep, 0x800c1864);
WEAK_SYMBOL_AT(installIndexedStep2, 0x800c1b84);
WEAK_SYMBOL_AT(expireHeightSequence, 0x800c1d24);
WEAK_SYMBOL_AT(advanceIdleHeightSequence, 0x800c1a08);
WEAK_SYMBOL_AT(callPairAdvanceSubstep, 0x800c19c4);
WEAK_SYMBOL_AT(selectOrAdvanceSubstate, 0x800c1ff8);
WEAK_SYMBOL_AT(stateStepDataTable, 0x800c217c);
