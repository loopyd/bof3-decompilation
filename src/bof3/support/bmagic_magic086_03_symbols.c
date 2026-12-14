#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stateCounterRecordAdvance, 0x801eeee0);
WEAK_SYMBOL_AT(stateSubmitRecordEffect, 0x801eee44);
WEAK_SYMBOL_AT(dispatchTintedFan, 0x801ef2bc);
WEAK_SYMBOL_AT(renderFanTrianglesTinted, 0x801ef424);
WEAK_SYMBOL_AT(dispatchDepthSegments, 0x801ef70c);
