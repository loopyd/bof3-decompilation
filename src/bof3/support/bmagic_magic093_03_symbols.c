#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stateSeedRecordSlots, 0x801eed04);
WEAK_SYMBOL_AT(stateShadeBattlerPalette, 0x801ef108);
WEAK_SYMBOL_AT(renderRingBandQuads, 0x801efae8);
WEAK_SYMBOL_AT(averageBattlerPosition, 0x801f0670);

/* Dispatches on work byte 2, increments byte 0xB and tests bytes 0 and 2 before further calls. */
WEAK_SYMBOL_AT(dispatchAdvanceGatedCalls, 0x801ef41c);
