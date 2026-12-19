#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(applyMainLookupRecord, 0x8014dd3c);
WEAK_SYMBOL_AT(appendRenderPrim, 0x8014e5a0);
WEAK_SYMBOL_AT(findPendingWorldRecord, 0x801a7ad8);
WEAK_SYMBOL_AT(routeLookupRecordTable, 0x801fcf84);
