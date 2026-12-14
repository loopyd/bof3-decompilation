#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(renderWorkObjectMatrix, 0x801ef3a8);
WEAK_SYMBOL_AT(forwardBattleIdleFlag, 0x801eed38);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(callDispatchCountdownStage, 0x801ef0a8);
WEAK_SYMBOL_AT(stateCountdownCopyTriplet, 0x801ef130);
WEAK_SYMBOL_AT(stateRampCountdownRearm, 0x801ef23c);
WEAK_SYMBOL_AT(callDispatchDecrementStage, 0x801efbec);
WEAK_SYMBOL_AT(stateCountdownClearSlot, 0x801efd84);
WEAK_SYMBOL_AT(callDispatchIncrementStage, 0x801efe00);
WEAK_SYMBOL_AT(dispatchWorkState, 0x801eec04);
WEAK_SYMBOL_AT(dispatchWorkSubstep, 0x801eeddc);
WEAK_SYMBOL_AT(decreaseWorkRamp, 0x801eeee4);
WEAK_SYMBOL_AT(tickPairedCountdown, 0x801ef048);
WEAK_SYMBOL_AT(rampChannelDuringCountdown, 0x801eef34);
WEAK_SYMBOL_AT(rampThenDecrementCounter, 0x801eefb8);
