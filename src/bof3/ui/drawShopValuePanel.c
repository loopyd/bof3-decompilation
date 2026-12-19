#include "bof3/ui/shop00_internal.h"

/* @source 0x801DDFB0
 * @behavior draws a two-row shop value panel and submits its position: calls
 *           renderPanelBacking with the panel kind constants 7 and 4, emits the
 *           16x16 icon through drawIconSpriteAt at (x + 7, y + 5) with the
 *           constants 16, 16 and 128, resolves one of the two icon palette
 *           shades through resolveTextHandle (0x1C normally, 0x1B when the variant
 *           byte is zero) and draws the first row label at (x + 42, y + 7)
 *           with drawEncodedTextAt. It then draws the two value rows: each row
 *           emits its label through drawEncodedTextAt at x + 6 and y + 25 or
 *           y + 41 with the shade 0 when the matching bit of the flags word is
 *           set and 7 otherwise, plus the texture 0x85, and its text through
 *           drawTextBufferAt at (x + 94, same y) with the row string upperOptionLabelStrings or
 *           brightenGreenWrapPrimitives. Finally it submits the cursor position through
 *           drawCursorMarker at (x + 8, row * 16 + y + 28).
 * @status exact
 * @match 100.00
 * @residual none
 *
 * The row pitch of the submitted cursor position is shifted into a named u16
 * local before the call: with the shift inlined the compiler emits
 * `addu a1,s5,a1`, while the named shift result makes it keep the original
 * `addu a1,a1,s5`. Two other shapes are load-bearing: the first palette shade
 * is a short-lived u32 local, which the compiler materializes straight into a0
 * with the pre-store in the branch delay slot, and the label x offset is an s16
 * local assigned before the first drawEncodedTextAt call so the add fills the
 * resolveTextHandle delay slot; an s32 spelling of that label local grows the
 * frame. The u8 `color` local supplies the original's single `andi 0xff`.
 */
void drawShopValuePanel(s16 x, s16 y, u32 flags, u8 row, u8 variant) {
  s16 left;
  s16 right;
  s16 text_y;
  u16 row_offset;
  u8 color;
  u32 shade;
  u32 texture;

  renderPanelBacking(x, y, 7, 4);
  drawIconSpriteAt(20, (u16)(x + 7), (u16)(y + 5), 16, 16, 128);
  shade = 0x1C;
  if (variant == 0) {
    shade = 0x1B;
  }
  texture = resolveTextHandle(shade);
  left = (s16)(x + 6);
  drawEncodedTextAt((s16)(x + 42), (s16)(y + 7), 0, 0xFF, texture);

  color = (flags & 1) ? 0 : 7;
  drawEncodedTextAt((s16)left, (s16)(y + 25), color, 0xFF, resolveTextHandle(0x85));
  right = (s16)(x + 94);
  text_y = (s16)(y + 25);
  drawTextBufferAt(right, text_y, color, upperOptionLabelStrings);

  color = (flags & 2) ? 0 : 7;
  drawEncodedTextAt((s16)left, (s16)(y + 41), color, 0xFF, resolveTextHandle(0x85));
  text_y = (s16)(y + 41);
  drawTextBufferAt(right, text_y, color, brightenGreenWrapPrimitives);

  row_offset = (u16)((u32)row << 4);
  drawCursorMarker((u16)(x + 8), (u16)(row_offset + y + 28), 0);
}
