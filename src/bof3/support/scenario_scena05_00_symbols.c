#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(findPendingWorldRecord, 0x801a7ad8);
WEAK_SYMBOL_AT(armEffectGroup1, 0x801fd460);
WEAK_SYMBOL_AT(armEffectGroup12, 0x801fd49c);

/* This span contains 8 local function pointers. */
WEAK_SYMBOL_AT(coordinateHandlerSpan, 0x801fd688);
WEAK_SYMBOL_AT(requestSinglePartyMember, 0x801fd404);
WEAK_SYMBOL_AT(seedCountdownPositionRecord, 0x801f7554);
WEAK_SYMBOL_AT(requestFlag38Cue, 0x801fd178);
WEAK_SYMBOL_AT(requestFlag37Cue, 0x801fd208);
WEAK_SYMBOL_AT(setFlag2Mode, 0x801fcaa0);
WEAK_SYMBOL_AT(markIndexedRecord, 0x801fd298);
WEAK_SYMBOL_AT(coordinateHandlerTail, 0x801fd6a8);
