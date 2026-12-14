#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(frontendHandlerTable, 0x801d1750);
WEAK_SYMBOL_AT(dispatchSelectedHandler, 0x801d0c04);
WEAK_SYMBOL_AT(enterModeAndAdvance, 0x801d0c98);
