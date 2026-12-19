#include "bof3/battle/battle15_internal.h"

/**
 * @source 0x80097D58
 * Slot 0 of the selection finalize substate table at 0x800B4408.
 * @behavior Configure the active selection slot from its selection-kind flags.
 * @status exact
 * @match 100.00
 * @residual none
 */
void armFinalizeSlotKind(void)
{
    u8 *slot;
    u16 kind;

    slot = activeSelectionSlotState;
    kind = *(u16 *)(slot + 2);
    if ((selectionKindFlagsTable[kind].flags & 0x20) != 0) {
        slot[0] = 0x40;
    } else {
        slot[0] = 0x80;
    }
    D_801462E4 = 1;
    panelExitHighState = 0;
    battleSelectionGate = 1;
}
