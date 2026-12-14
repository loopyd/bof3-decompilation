#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(forwardBattleIdleFlag, 0x801ef048);
WEAK_SYMBOL_AT(dispatchActiveSlots, 0x801eec04);
WEAK_SYMBOL_AT(stateResetClaimRecords, 0x801eed04);
WEAK_SYMBOL_AT(stateSpawnSlotGroups, 0x801ef130);
WEAK_SYMBOL_AT(stateCountdownSpawnSlots, 0x801ef324);
WEAK_SYMBOL_AT(stateCountdownArmMotion, 0x801efa2c);
WEAK_SYMBOL_AT(stateIntegrateMotion, 0x801efad4);
WEAK_SYMBOL_AT(callStepDrawActive, 0x801efd7c);
WEAK_SYMBOL_AT(stateSeedSlotTransform, 0x801efe04);
WEAK_SYMBOL_AT(stateCountdownDropTransform, 0x801efe90);
WEAK_SYMBOL_AT(stateAllocateSlot, 0x801f04a4);
