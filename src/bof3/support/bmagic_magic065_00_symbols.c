#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(lookupParticipantCountdown, 0x800aff98);
WEAK_SYMBOL_AT(stateRaiseFlagGate, 0x801ef1cc);
WEAK_SYMBOL_AT(callWorkStepGuarded, 0x801ef250);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(stateSelectEquipmentObject, 0x801eec90);
WEAK_SYMBOL_AT(stateCountdownClearFlag, 0x801ef08c);
WEAK_SYMBOL_AT(statePushEquipmentCue, 0x801ef134);
WEAK_SYMBOL_AT(stateReadinessCountdownAdvance, 0x801ef328);
WEAK_SYMBOL_AT(callReadinessDecrementAdvance, 0x801ef394);
WEAK_SYMBOL_AT(chanceMultipliers, 0x801ef508);
