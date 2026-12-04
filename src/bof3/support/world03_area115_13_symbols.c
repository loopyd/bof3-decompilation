#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(claimRandomFrontRecords, 0x801f41bc);
WEAK_SYMBOL_AT(advanceWorkSequenceStep, 0x801f4528);
WEAK_SYMBOL_AT(applyMainLookupRecord, 0x8014dd3c);
WEAK_SYMBOL_AT(appendRenderPrim, 0x8014e5a0);
