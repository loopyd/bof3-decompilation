#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(renderRadiiOrangeBlack, 0x801f4490);
WEAK_SYMBOL_AT(renderConvertedCentreRim, 0x801f53bc);
WEAK_SYMBOL_AT(seedEffectEntryFrom, 0x801f5820);
WEAK_SYMBOL_AT(renderTranslucentSectorFan, 0x801f46ec);
WEAK_SYMBOL_AT(renderBeamBetweenPoints, 0x801f48e8);
WEAK_SYMBOL_AT(renderRotatedOffsetsBlue, 0x801f5580);

/* This span contains 16 local function pointers. */
WEAK_SYMBOL_AT(workStepHandlerSpan, 0x801f5f78);
WEAK_SYMBOL_AT(seedPositionCueRecord, 0x801f5ba0);
WEAK_SYMBOL_AT(advancePositionTimerCue, 0x801f36a0);
WEAK_SYMBOL_AT(decreaseAngleBatchCue, 0x801f3994);
WEAK_SYMBOL_AT(stepCycleCue, 0x801f3cdc);
WEAK_SYMBOL_AT(advanceThresholdRampCue, 0x801f3f50);
WEAK_SYMBOL_AT(increaseAngleCountdownCue, 0x801f3878);
WEAK_SYMBOL_AT(decreaseWorkPairCountdown, 0x801f3d98);
WEAK_SYMBOL_AT(tickClampedCounter, 0x801f400c);
WEAK_SYMBOL_AT(setConditionalFlagPair, 0x801f59f4);
