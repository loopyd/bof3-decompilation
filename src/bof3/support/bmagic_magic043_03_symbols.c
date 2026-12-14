#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(forwardBattleIdleFlag, 0x801ef300);
WEAK_SYMBOL_AT(runEachActiveStep, 0x801eec18);
WEAK_SYMBOL_AT(resourceReserveActionSlots, 0x801eed30);
WEAK_SYMBOL_AT(stateCountdownSubmitEffect, 0x801eeef0);
WEAK_SYMBOL_AT(stateIncrementRecordCounters, 0x801eef98);
WEAK_SYMBOL_AT(dispatchProjectDrawPop, 0x801ef3a4);
WEAK_SYMBOL_AT(stateSeedMotionHeading, 0x801ef42c);
WEAK_SYMBOL_AT(projectWorkTableAngle, 0x801ef72c);
WEAK_SYMBOL_AT(renderGouraudQuadBand, 0x801ef7f8);
