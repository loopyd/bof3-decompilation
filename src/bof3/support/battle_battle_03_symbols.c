#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(invokeHelper, 0x8019b0ec);
WEAK_SYMBOL_AT(pickRandomLocalId, 0x800a94a8);
WEAK_SYMBOL_AT(pickRandomEnemyId, 0x800a955c);
WEAK_SYMBOL_AT(applyMainLookupRecord, 0x8014dd3c);
WEAK_SYMBOL_AT(appendRenderPrim, 0x8014e5a0);
WEAK_SYMBOL_AT(mathBaseDamageAmount, 0x801dcad8);
WEAK_SYMBOL_AT(pickWeightedLocalSlot, 0x801e2e30);
