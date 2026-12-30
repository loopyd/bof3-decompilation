#include "bof3/battle/battle15_internal.h"

extern void drawEncodedTextAt(s32 x, s32 y, s32 arg2, u32 arg3, u32 arg4); /* @source 0x8014F800 */

/* @behavior Draws the three battle panel slots with their cursor sprites and
 * label records. When the selection byte at 0x801462E5 has both its high bit
 * and the loop slot set, that slot is redrawn with the dedicated cursor label
 * and its own two-byte label record; otherwise the shared label row is used.
 * After the loop the same byte selects the final cursor pass.
 * @source 0x800B0B0C
 * @status exact
 * @match 100.00
 * @residual none
 */
void drawBattlePanelSlots(s16 base_x, s16 base_y) {
  s16 cursor_y;
  u16 slot_x;
  u16 slot_offset;
  u8  slot;
  u8  active;
  u8  selection;

  cursor_y = base_y + 3;
  slot = 0;
  do {
    slot_offset = slot * 0x30;
    slot_x = base_x + slot_offset;
    drawFramedTexturedPanel(slot_x, base_y, 0x2D, 0x14, 0, clutBank);
    selection = selectionCursor;
    if (selection & 0x80) {
      active = selection & 0x7F;
      if (slot == active) {
        drawEncodedTextAt((s16)(base_x + (slot_offset + 4)), (s16)cursor_y, 0, 0x10,
                      (u32)&panelSlotLabels[slot * 3]);
        drawSpriteRecordTable(slot_x, base_y, cursorLabelString0, 1);
      } else {
        drawEncodedTextAt((s16)(base_x + (slot_offset + 4)), (s16)cursor_y, 7, 0x10,
                      (u32)&panelSlotLabels[slot * 3]);
        drawSpriteRecordTable(slot_x, base_y, cursorLabelString1, 1);
      }
    } else {
      drawEncodedTextAt((s16)(base_x + (slot_offset + 4)), (s16)cursor_y, 0, 0x10,
                    (u32)&panelSlotLabels[slot * 3]);
      drawSpriteRecordTable(slot_x, base_y, cursorLabelString1, 1);
    }
    slot++;
  } while (slot < 3);

  selection = selectionCursor;
  if (!(selection & 0x80)) {
    active = selection & 0x7F;
    drawCursorMarker((u16)(base_x + active * 0x30), (u16)(base_y + 4), 0);
  }
}
