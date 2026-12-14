#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(scaleEntityView, 0x801c2710);
WEAK_SYMBOL_AT(clearMapRows, 0x801f32b0);
WEAK_SYMBOL_AT(stampTieredMapRows, 0x801f3328);
WEAK_SYMBOL_AT(matchFacingFlagCue, 0x801f3194);
