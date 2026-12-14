#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(renderWorkObjectMatrix, 0x801ef118);
WEAK_SYMBOL_AT(decrementCountdownInvokeHelper, 0x801f0650);
WEAK_SYMBOL_AT(forwardBattleIdleFlag, 0x801eee70);
WEAK_SYMBOL_AT(callStepActiveRecords, 0x801eec04);
WEAK_SYMBOL_AT(setupPoolSlotsBand, 0x801eece4);
WEAK_SYMBOL_AT(renderGreyCentreFan, 0x801ef1c8);
WEAK_SYMBOL_AT(renderInnerGouraudRing, 0x801ef7a4);
WEAK_SYMBOL_AT(dispatchTexturedBand, 0x801efaf4);
WEAK_SYMBOL_AT(stateHeadingRangeAdvance, 0x801f037c);
WEAK_SYMBOL_AT(resourceClaimPoolBatch, 0x801f0494);
WEAK_SYMBOL_AT(renderFanTrianglesTinted, 0x801f06ac);
WEAK_SYMBOL_AT(decrementSeedRecordPose, 0x801f09e0);
WEAK_SYMBOL_AT(reserveFreePoolRecord, 0x801f1110);

/* Dispatches on work byte 2 and tests bytes 0 and 2 before further calls. */
WEAK_SYMBOL_AT(dispatchStepGatedCalls, 0x801eef14);
