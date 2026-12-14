#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(stateFlagModeSwitch, 0x800c1a34);
WEAK_SYMBOL_AT(initModeFlagBit, 0x800c1ac8);
