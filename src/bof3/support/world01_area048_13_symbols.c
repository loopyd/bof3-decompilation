#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(invokeHelper, 0x8019b0ec);
WEAK_SYMBOL_AT(selectStateByCoordinates, 0x801f4c28);
WEAK_SYMBOL_AT(chooseFlaggedStepOffset, 0x801f2c48);
WEAK_SYMBOL_AT(initializeFlaggedCoordinates, 0x801f2ca4);
WEAK_SYMBOL_AT(seedFlaggedCoordinatePairs, 0x801f2d64);
WEAK_SYMBOL_AT(selectStatusByMode, 0x801f4ab4);
