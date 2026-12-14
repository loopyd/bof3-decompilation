#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(callRecordStepRender, 0x801ef384);
WEAK_SYMBOL_AT(setupDelayedPhaseSeed, 0x801ef40c);
WEAK_SYMBOL_AT(stepRadiusShrinkProject, 0x801ef5cc);
WEAK_SYMBOL_AT(stepAngleSpinLifetime, 0x801ef880);
WEAK_SYMBOL_AT(callRecordStepRender2, 0x801efd7c);
WEAK_SYMBOL_AT(setupPositionTintSeed, 0x801efe04);
WEAK_SYMBOL_AT(stepAngleCountdownReload, 0x801effe8);
