#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(runEachActiveStep, 0x801eec04);
WEAK_SYMBOL_AT(stateSeedPoolRecords, 0x801eed0c);
WEAK_SYMBOL_AT(stateSampledTurnAdvance, 0x801ef118);
WEAK_SYMBOL_AT(renderSpokeQuads, 0x801ef70c);
WEAK_SYMBOL_AT(renderTintedTextureQuad, 0x801f01a4);
WEAK_SYMBOL_AT(averageEligibleRecords, 0x801f0544);
WEAK_SYMBOL_AT(jitterHandlerTable, 0x801f065c);
