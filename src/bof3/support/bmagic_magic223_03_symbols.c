#include "bof3/bof3.h"

WEAK_SYMBOL_AT(scratchpadTypeFlagsTable, 0x1f800000);
WEAK_SYMBOL_AT(appendRenderPrim, 0x8014e5a0);

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(decrementRaiseTargetZero2, 0x801eef4c);
WEAK_SYMBOL_AT(stateCountdownGlobalStep, 0x801ef18c);
WEAK_SYMBOL_AT(setFlagsWhenClear, 0x801eefb4);
