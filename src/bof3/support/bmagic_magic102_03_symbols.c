#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(dispatchWorkStep, 0x801eec14);
WEAK_SYMBOL_AT(stateSeedDistanceTables, 0x801eec80);
WEAK_SYMBOL_AT(stateAccumulateGridHeights, 0x801ef2b8);
WEAK_SYMBOL_AT(stateRestorePrimCommands, 0x801efd7c);
WEAK_SYMBOL_AT(renderSampledCellQuads, 0x801efefc);
WEAK_SYMBOL_AT(renderRotatedCellQuads, 0x801f0488);
WEAK_SYMBOL_AT(renderPerspectiveCellQuad, 0x801f0778);
WEAK_SYMBOL_AT(tableAxisOriginOffsets, 0x801f0c94);
