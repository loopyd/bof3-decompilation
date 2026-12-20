#include "bof3/bof3.h"

WEAK_SYMBOL_AT(appendRenderPrim, 0x8014e5a0);
WEAK_SYMBOL_AT(mathSineFixed, 0x801782fc);
WEAK_SYMBOL_AT(mathCosineFixed, 0x801783c8);

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(renderWorkObjectMatrix, 0x801ef69c);
WEAK_SYMBOL_AT(clearQueuedSlotState, 0x801e5988);
WEAK_SYMBOL_AT(forwardBattleRaiseFlag, 0x801eeedc);
WEAK_SYMBOL_AT(dispatchDrawStage, 0x801eef74);
WEAK_SYMBOL_AT(setupRadiusPoolRecords, 0x801ef080);
