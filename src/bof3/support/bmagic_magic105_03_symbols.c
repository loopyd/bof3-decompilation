#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(checkCountdownGlobalStep, 0x801ef2a0);
WEAK_SYMBOL_AT(forwardBattleIdleFlag, 0x801eef18);
WEAK_SYMBOL_AT(dispatchActiveRecordRender, 0x801eec14);
WEAK_SYMBOL_AT(stateSpawnRecordAdvance, 0x801ef124);
WEAK_SYMBOL_AT(renderChainedQuadStrip, 0x801ef3a0);
WEAK_SYMBOL_AT(dispatchSubstepService, 0x801ef8c4);
WEAK_SYMBOL_AT(stateSeedRenderBlock, 0x801ef930);
