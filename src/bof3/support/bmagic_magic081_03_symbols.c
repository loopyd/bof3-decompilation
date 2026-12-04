#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(checkCountdownGlobalStep, 0x801ef2a0);
WEAK_SYMBOL_AT(runEachOccupiedStep, 0x801eec30);
WEAK_SYMBOL_AT(callDispatchSpawnStage, 0x801ef058);
WEAK_SYMBOL_AT(setupPoseClaimSlot, 0x801ef0b8);
WEAK_SYMBOL_AT(callDispatchActionStage, 0x801ef330);
WEAK_SYMBOL_AT(renderRadiusRampMotion, 0x801ef44c);
