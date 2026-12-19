#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(submitWorkRecordPair, 0x801f36b4);
WEAK_SYMBOL_AT(seedCueRetryRecord, 0x801f38f0);
WEAK_SYMBOL_AT(seedWorkSequence, 0x801f3b5c);
WEAK_SYMBOL_AT(workRecordCursorState, 0x80146884);
