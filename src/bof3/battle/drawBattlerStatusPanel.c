#include "bof3/battle/battle03_internal.h"

/* @source 0x801D8AE4
 * @behavior Draws the battle status panel of the battler whose panel index is
 * arg2 at the anchor (arg0, arg1): opens the 0x3C0-texture draw mode, emits the
 * tileDimensions row-8 panel tile at (arg0, arg1 + 2), the row-9 colour tile at
 * (arg0 + 6, arg1 + 0xB) and the two quadrangle caps from quadCornerOffsets rows 2 and
 * 3 at (arg0, arg1) and (arg0, arg1 + 0x13); the red/green/blue channels come
 * from palette entry 1 of the CLUT bank byte clutBank. It then reads byte
 * +0x7F of the 0x118-byte enemyReserveRecordsTable record selected by arg2 - 3: when that
 * byte reads 1 it submits the record's textured gauge through
 * renderBattlerStatusGauge at (arg0 + 6, arg1 + 0xA) with the current panel
 * object bytes +0x0B/+0x0D as the two gauge widths, otherwise it blanks the
 * numeric field through drawDecimalGlyphRun at (arg0 + 0x24, arg1 + 0xC). When canReuseUiOwner accepts
 * that index it draws the record's text pointer at +0x74 through drawStyledTextRun
 * at (arg0 + 4, arg1 + 3), and finally outlines the box from
 * (arg0 + 2, arg1 + 2) through (arg0 + 0x49, arg1 + 0x12) with four
 * semi-transparent sprite prims: the top and left edges from texture page 1 and
 * the right and bottom edges from texture page 0. The only caller,
 * renderPanelActivateTask, feeds it the active panel halfwords +0x04/+0x06 and panel byte
 * +0x0A.
 * @status exact
 * @match 100.00
 * @residual none
 */
void drawBattlerStatusPanel(s32 arg0, s32 arg1, s32 arg2) {
  s32 palette_offset;
  u16 palette;
  u8  red;
  u8  green;
  u8  blue;
  u8  index;
  s32 x;
  s32 y;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, GetTPage(0, 0, 0x3c0, 0), 0);
  index = arg2 - 3;
  appendRenderPrim(1, 0x0c);
  palette_offset = ((clutBank * 2) + 1) * 32;
  palette = *(u16*)(PSX_PTR(u8, 0x80033A08u) + palette_offset);
  red = (palette & 0x1f) << 3;
  green = (palette >> 2) & 0xf8;
  blue = (palette >> 7) & 0xf8;
  drawTableTilePrim((s16)arg0, (s16)(arg1 + 2), 8, 1);
  drawColorTilePrim((s16)(arg0 + 6), (s16)(arg1 + 0xb), 9, 0, 0);
  drawQuadTemplateColor((s16)arg0, (s16)arg1, 2, 1);
  drawQuadTemplateColor((s16)arg0, (s16)(arg1 + 0x13), 3, 1);
  /* Preserve the anchors for the outline; reuse the consumed formals for
   * the final edge coordinates below so the two phases stay distinct. */
  x = arg0;
  y = arg1;
  if (enemyStatusModeTable[index * 0x118] == 1) {
    renderBattlerStatusGauge((s16)(arg0 + 6), (s16)(arg1 + 0xa),
                              ((u8*)battlePanelRoot)[0xb], ((u8*)battlePanelRoot)[0xd], 1);
  } else {
    drawDecimalGlyphRun((s16)(arg0 + 0x24), (s16)(arg1 + 0xc), 0, 0xffff);
  }
  if (canReuseUiOwner(index) != 0) {
    drawStyledTextRun((s16)(x + 4), (s16)(y + 3), 0, 8,
                  &enemyRecordNameTable[index * 0x118]);
  }
  drawSpriteAbrFull((s16)(x + 2), (s16)(y + 2), (s16)(x + 0x49),
                       (s16)(y + 2), red, green, blue);
  drawSpriteAbrFull((s16)(x + 2), (s16)(y + 3), (s16)(x + 2),
                       (s16)(y + 0x12), red, green, blue);
  drawSpriteAbrHalf((s16)(x + 0x49), (s16)(y + 2), (s16)(x + 0x49),
                       (s16)(y + 0x12), red, green, blue);
  arg0 = x + 0x49;
  arg1 = y + 0x12;
  drawSpriteAbrHalf((s16)(x + 2), (s16)arg1, (s16)arg0,
                       (s16)arg1, red, green, blue);
}
