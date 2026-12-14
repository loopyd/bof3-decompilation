#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stateCountdownRaiseFlag, 0x801ef3d4);
WEAK_SYMBOL_AT(dispatchDrawStage, 0x801eec24);
WEAK_SYMBOL_AT(renderFadeGouraudRing, 0x801ef4f0);
WEAK_SYMBOL_AT(callDispatchFlatLines, 0x801ef7a0);
WEAK_SYMBOL_AT(callDispatchStarEdges, 0x801efc28);
WEAK_SYMBOL_AT(seedDirectionPositionCue, 0x801ef0f0);
WEAK_SYMBOL_AT(publishShortDelayPhase, 0x801ef844);
WEAK_SYMBOL_AT(decrementOnTimer, 0x801f026c);
WEAK_SYMBOL_AT(publishLongDelayPhase, 0x801efca0);
