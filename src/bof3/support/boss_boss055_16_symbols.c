#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(workStepHandlerTable, 0x800c35d4);
WEAK_SYMBOL_AT(finishOrContinue, 0x800c31f0);
WEAK_SYMBOL_AT(stateStepHandlerTable, 0x800c35b4);
WEAK_SYMBOL_AT(overlayEntryTable, 0x800c3534);
