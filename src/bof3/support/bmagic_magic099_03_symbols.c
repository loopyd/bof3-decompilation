#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stateCounterRecordDecrement, 0x801eee70);
WEAK_SYMBOL_AT(stateRaiseFlagCall, 0x801ef0ec);
WEAK_SYMBOL_AT(stateRecordIndexStride, 0x801ef374);
WEAK_SYMBOL_AT(stateRecordIndexCountdown, 0x801ef44c);
WEAK_SYMBOL_AT(callFanPopActive, 0x801ef4c4);
WEAK_SYMBOL_AT(reseedScratchRotationPhase, 0x801ef554);
WEAK_SYMBOL_AT(statePhaseRampCountdown, 0x801ef654);
WEAK_SYMBOL_AT(incrementProjectCountDown2, 0x801ef6c4);
WEAK_SYMBOL_AT(renderJitteredQuadRibbon, 0x801ef8f0);
WEAK_SYMBOL_AT(reseedScratchRotationOffset, 0x801f0090);
WEAK_SYMBOL_AT(stateRampCountdownAdvance, 0x801f01ac);
WEAK_SYMBOL_AT(renderGouraudBandOver, 0x801f043c);
WEAK_SYMBOL_AT(renderFanTintedJittered, 0x801f070c);
