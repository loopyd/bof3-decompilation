#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(setupApproachStep, 0x801f32fc);
WEAK_SYMBOL_AT(resetFlag32Position, 0x801f2c48);
WEAK_SYMBOL_AT(setFlag32Offset, 0x801f2d04);
WEAK_SYMBOL_AT(advanceMaskedOffset, 0x801f2e50);
WEAK_SYMBOL_AT(selectCoordinateMask, 0x801f3534);
WEAK_SYMBOL_AT(clearTimedMapPair, 0x801f2d84);
WEAK_SYMBOL_AT(drawCoordinateList, 0x801f2ecc);
WEAK_SYMBOL_AT(scanActivePosition, 0x801f3078);
WEAK_SYMBOL_AT(selectStepByCoordinates, 0x801f34ac);
