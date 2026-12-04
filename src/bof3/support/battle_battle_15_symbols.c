#include "bof3/bof3.h"

/* Addresses this target names but has not lifted: each entry binds the
 * reviewed name to the payload address so the map row is tracked. */
WEAK_SYMBOL_AT(menuStepListCursor, 0x8009704c);
WEAK_SYMBOL_AT(initSelectionBattlerSlot, 0x80097778);
WEAK_SYMBOL_AT(menuStepPagedCursor, 0x80098450);
WEAK_SYMBOL_AT(dispatchLocalPanelSlots, 0x8009bbe8);
WEAK_SYMBOL_AT(renderOptionPanelRow, 0x800b4220);
WEAK_SYMBOL_AT(appendRenderPrim, 0x8014e5a0);
WEAK_SYMBOL_AT(resolveBattlerDamageAmount, 0x801dc044);
WEAK_SYMBOL_AT(clearQueuedSlotBytes, 0x801e5988);
