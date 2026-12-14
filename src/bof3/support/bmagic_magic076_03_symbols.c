#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(decrementSubmitCellStore, 0x801eef5c);
WEAK_SYMBOL_AT(stateCounterRecordAdvance, 0x801ef00c);
WEAK_SYMBOL_AT(forwardBattleIdleFlag, 0x801ef288);
WEAK_SYMBOL_AT(stateCountdownAdvance, 0x801ef5f0);
WEAK_SYMBOL_AT(renderTintedDiscFan, 0x801efea8);
WEAK_SYMBOL_AT(renderTintedTextureQuad, 0x801ef698);
WEAK_SYMBOL_AT(dispatchWorkState, 0x801eec28);
WEAK_SYMBOL_AT(dispatchWorkSubstep, 0x801ef374);
