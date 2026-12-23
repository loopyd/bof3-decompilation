#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(noopHandler, 0x801ce758);
WEAK_SYMBOL_AT(decodeFrontWorkRecord, 0x8014db98);
WEAK_SYMBOL_AT(queueUnprojectedActiveWork, 0x8014d4e0);
WEAK_SYMBOL_AT(streamSlotReserveTable, 0x80146518);
