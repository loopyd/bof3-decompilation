#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stateRaiseFlagInvoke, 0x801eeefc);
WEAK_SYMBOL_AT(stateBattleCountdownExpire, 0x801ef1d0);
WEAK_SYMBOL_AT(setupActionSlotsBands, 0x801eec80);
WEAK_SYMBOL_AT(queueSelectedActionSlot, 0x801eedfc);
WEAK_SYMBOL_AT(callWorkStepDraw, 0x801ef248);
WEAK_SYMBOL_AT(stateSeedWorkCountdown, 0x801ef2d8);
WEAK_SYMBOL_AT(stateCountdownReleaseSlot, 0x801ef388);
