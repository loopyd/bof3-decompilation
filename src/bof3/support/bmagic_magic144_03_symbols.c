#include "bof3/bof3.h"

WEAK_SYMBOL_AT(completeBattlerTarget, 0x800af814);
WEAK_SYMBOL_AT(appendRenderPrim, 0x8014e5a0);
WEAK_SYMBOL_AT(mathSineFixed, 0x801782fc);
WEAK_SYMBOL_AT(mathCosineFixed, 0x801783c8);

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(renderPerSteppingTexels, 0x801ef818);
WEAK_SYMBOL_AT(renderJitteredScreenFan, 0x801f01d0);
WEAK_SYMBOL_AT(dispatchWorkSubstep, 0x801eeee0);
