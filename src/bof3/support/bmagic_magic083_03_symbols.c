#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stateCountdownProjectPosition, 0x801efedc);
WEAK_SYMBOL_AT(stateCountdownSubmitRecord, 0x801ef1dc);
WEAK_SYMBOL_AT(stateReservePoolRecords, 0x801ef2f8);
WEAK_SYMBOL_AT(renderFanTrianglesTinted, 0x801ef844);

/* Dispatches on work byte 2 and tests bytes 0 and 2 before further calls. */
WEAK_SYMBOL_AT(dispatchStepGatedCalls, 0x801ef14c);
WEAK_SYMBOL_AT(integrateHeightCountdown, 0x801f0104);
WEAK_SYMBOL_AT(stepExpandingOrbit, 0x801f038c);
