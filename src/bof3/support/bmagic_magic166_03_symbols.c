#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(forwardBattleIdleFlag, 0x801eee90);
WEAK_SYMBOL_AT(renderFlatWedgesRadii, 0x801ef380);
WEAK_SYMBOL_AT(dispatchWorkState, 0x801eec04);
WEAK_SYMBOL_AT(seedLinkedEffectPool, 0x801eed04);
