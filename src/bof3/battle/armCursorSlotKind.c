#include "bof3/battle/battle15_internal.h"

/* Entry-list lookup of the main executable: the work-block index byte and the
 * scroll byte select the byte run this body walks.
 * @source 0x80166AE4 */
extern u8 *func_80166AE4(u8 arg0, u8 arg1, u32 arg2);

/* @source 0x8009761C
 * @behavior List-cursor substate index 3: resolves the selected list entry
 *   through the main executable entry-list lookup at the cursor byte
 *   selectionStateCursor, reads the selection-kind flags byte at
 *   selectionKindFlagsTable[kind] and arms the active selection slot kind byte 0x801EB4D8[0]
 *   from those flags: 0xC0 when bit 0x80 is set, 0x40 when bits 0x10 and 0x20
 *   are set, 0x80 when only bit 0x10 is set, and the message-slot work byte
 *   0x801EBF08[5] when bit 0x10 is clear; it then stores 4 into the battle
 *   substate byte 0x801462E3 and 3 into the confirm-substate byte 0x801462E4.
 *   When bit 0x40 of the kind flags is set it arms nothing and stores 5 (bit
 *   0x10 set) or 4 into 0x801462E3 before returning.
 * @status exact
 * @match 100.00
 * @residual none
 */
void armCursorSlotKind(void) {
  u8 *entries;
  u8 kind;
  u8 flags;

  entries = func_80166AE4(shopWorkBlockState, selectionScroll, 1);
  kind = entries[selectionStateCursor];
  flags = selectionKindFlagsTable[kind].flags;
  if ((flags & 0x40) != 0) {
    if ((flags & 0x10) != 0) {
      D_801462E3 = 5;
    } else {
      D_801462E3 = 4;
    }
    return;
  }
  if ((flags & 0x80) != 0) {
    activeSelectionSlotState[0] = 0xC0;
  } else if ((flags & 0x10) != 0) {
    if ((flags & 0x20) != 0) {
      activeSelectionSlotState[0] = 0x40;
    } else {
      activeSelectionSlotState[0] = 0x80;
    }
  } else {
    activeSelectionSlotState[0] = battleMessageSlotState[5];
  }
  D_801462E3 = 4;
  D_801462E4 = 3;
}
