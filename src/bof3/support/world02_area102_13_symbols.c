#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stepIdleSelectQueue, 0x801f2d04);
WEAK_SYMBOL_AT(stepIdleSelectQueue2, 0x801f3388);
WEAK_SYMBOL_AT(restoreChannelBelowThreshold, 0x801f3630);
WEAK_SYMBOL_AT(stepIndexedSequence, 0x801f3408);
