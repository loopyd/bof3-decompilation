#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(workStepHandlerTable, 0x801f0984);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);

/* Dispatches on work byte 2. Byte 4 selects the draw path when bytes 0 and 2 are set. */
WEAK_SYMBOL_AT(dispatchStepSelectDraw, 0x801eee34);
WEAK_SYMBOL_AT(dispatchWorkState, 0x801eec04);
WEAK_SYMBOL_AT(tickAndDecrement, 0x801ef484);
