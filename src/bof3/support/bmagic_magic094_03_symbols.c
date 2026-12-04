#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotBytes, 0x801e5988);
WEAK_SYMBOL_AT(dispatchWorkByte1Pair, 0x801eec04);
WEAK_SYMBOL_AT(stateSeedWorkPosition, 0x801eec5c);
WEAK_SYMBOL_AT(stateClampedRampCycle, 0x801ef078);
WEAK_SYMBOL_AT(renderRingQuadSweep, 0x801ef710);
