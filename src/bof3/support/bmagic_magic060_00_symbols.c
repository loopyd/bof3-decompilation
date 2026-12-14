#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(renderAsciiCellsPen1, 0x801ef590);
WEAK_SYMBOL_AT(renderDecimalCellsPen, 0x801efb00);
WEAK_SYMBOL_AT(renderScreenTintFill, 0x801f012c);
