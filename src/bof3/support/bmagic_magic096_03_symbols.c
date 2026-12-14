#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(renderWorkObjectMatrix, 0x801efa8c);
WEAK_SYMBOL_AT(decrementGlobalInvoke, 0x801ef3e0);
WEAK_SYMBOL_AT(forwardBattleIdleFlag, 0x801eee40);
WEAK_SYMBOL_AT(offsetPairTable, 0x801f0408);
WEAK_SYMBOL_AT(stateSeedActionSlots, 0x801eec84);
WEAK_SYMBOL_AT(stateCountdownRaiseTarget, 0x801eedd8);
WEAK_SYMBOL_AT(stateSeedJitterStep, 0x801eefb8);
WEAK_SYMBOL_AT(renderWorkObjectPlacement, 0x801ef43c);
WEAK_SYMBOL_AT(renderTexturedTriangleRing, 0x801ef4fc);
WEAK_SYMBOL_AT(averageBattlerPosition, 0x801f0164);

/* Copies five pointers, dispatches on work byte 2 and tests bytes 0 and 2 before further calls. */
WEAK_SYMBOL_AT(dispatchCopiedGatedCalls, 0x801eeee4);
