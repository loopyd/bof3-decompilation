#include "bof3/symbols.h"
WEAK_SYMBOL_AT(initModeFlagBit, 0x800c1cb0);

/* The low argument byte selects a guarded branch destination. */
WEAK_SYMBOL_AT(selectorCaseTargets, 0x800c1804);
WEAK_SYMBOL_AT(installFlaggedIndexedStep, 0x800c1860);
WEAK_SYMBOL_AT(installFlaggedNoopDispatch, 0x800c1a98);
WEAK_SYMBOL_AT(requestIndexedFlag, 0x800c1b84);
WEAK_SYMBOL_AT(clearGatedFlagPair, 0x800c190c);
WEAK_SYMBOL_AT(stateStepDataTable, 0x800c1d04);
