#include "bof3/ui/shop00_internal.h"

/* @source 0x801D6D6C
 * @behavior draws the shop screen's fixed three-row selector panel and marks
 *           the selected row: the 0x52 by 0x48 shaded rectangle at (x + 4,
 *           y + 4) through drawFramedTexturedPanel with the trailing constant 0 and the
 *           main-RAM CLUT-bank byte clutBank, its frame through renderPanelFrame
 *           at (x, y) with the constants 9 and 8, then the three row textures
 *           through drawEncodedTextAt at x + 0x1C and y + 0xB + row * 0x14 with the
 *           texture handles 0xD2 + row, the constant 0 and 0xFF, and finally
 *           the selected row's marker position through the panel coordinate
 *           helper drawCursorMarker at (x + 0x1C, y + 0xD + selectorRowState * 0x14)
 *           with the constant 0, so the overlay row index selectorRowState - the
 *           byte the sibling pad step func_801D3D84 walks up and down over the
 *           range 0..2 - selects the row the marker sits on. The callers pass
 *           the panel origin (0x6E, 0x4C), two of them sliding x with the frame
 *           timer.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRowSelectorPanel(s32 x, s32 y) {
  u8 row;
  s16 left;
  s16 top;

  left = x;
  top = y;
  drawFramedTexturedPanel((u16)(x + 4), (u16)(y + 4), 0x52, 0x48, 0, clutBank);
  renderPanelFrame((s16)x, (s16)y, 9, 8);
  for (row = 0; row < 3; row++) {
    drawEncodedTextAt((s16)(x + 0x1C), (s16)(top + ((u32)row * 0x14 + 0xB)),
                      0, 0xFF, resolveTextHandle((u16)(row + 0xD2)));
  }
  drawCursorMarker((u16)(left + 0x1C), (u16)(top + 0xD + selectorRowState * 0x14), 0);
}
