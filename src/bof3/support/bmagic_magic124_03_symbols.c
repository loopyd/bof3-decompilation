#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(decrementRaiseTargetZero2, 0x801eef88);
WEAK_SYMBOL_AT(dispatchDrawStage, 0x801eec14);
WEAK_SYMBOL_AT(stateSpawnPoolRecords, 0x801eedd8);
WEAK_SYMBOL_AT(stateCountdownScaleFade, 0x801eeff0);
WEAK_SYMBOL_AT(statePhaseScaleAdvance, 0x801ef5d8);
WEAK_SYMBOL_AT(statePhaseScaleRelease, 0x801ef654);
WEAK_SYMBOL_AT(dispatchFanQuads, 0x801f020c);
WEAK_SYMBOL_AT(renderTintTripletFan, 0x801f03e0);
WEAK_SYMBOL_AT(scratchpadWidthState, 0x1f800008);
WEAK_SYMBOL_AT(scratchpadCentreXState, 0x1f80000a);
