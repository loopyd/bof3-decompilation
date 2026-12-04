#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(renderWorkObjectMatrix, 0x801ef700);
WEAK_SYMBOL_AT(dispatchByte1DrawObject, 0x801eec10);
WEAK_SYMBOL_AT(stateCountersSubmitBattle, 0x801eeea8);
WEAK_SYMBOL_AT(dispatchWorkByte1Render, 0x801eef74);
WEAK_SYMBOL_AT(stateCopyPositionRearm, 0x801eeffc);
WEAK_SYMBOL_AT(advanceCountdownInvokeHelper, 0x801ef124);
WEAK_SYMBOL_AT(renderFixedQuadRing, 0x801ef9e4);
WEAK_SYMBOL_AT(publishPoseClaimSlots, 0x801eeccc);
