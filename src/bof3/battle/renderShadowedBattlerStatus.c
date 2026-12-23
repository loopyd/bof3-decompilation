#include "bof3/battle/battle03_internal.h"

/* @source 0x801D8690
 * @behavior Draws the battle status panel of the battler whose panel index is
 * panelIndex at the anchor (anchorX, anchorY) over an offset copy of itself: under
 * GetTPage(0, 0, 0x3C0, 0) it first emits the tileDimensions row-8 panel tile at
 * (anchorX + 4, anchorY + 8) and the two quadCornerOffsets quadrangle caps of rows 2 and 3
 * at (anchorX + 4, anchorY + 6) and (anchorX + 4, anchorY + 0x19) in palette entry 1, then
 * under GetTPage(0, 1, 0x3C0, 0) the panel itself in opaque palette entry 0:
 * the row-8 tile at (anchorX, anchorY + 2), the row-9 colour tile at
 * (anchorX + 6, anchorY + 0xB) and the caps of rows 2 and 3 at (anchorX, anchorY) and
 * (anchorX, anchorY + 0x13). The red/green/blue channels come from palette entry 1 of
 * the CLUT bank byte clutBank. It reads byte +0x7F of the 0x118-byte
 * enemyReserveRecordsTable record selected by panelIndex - 3: when that byte reads 1 it submits the
 * record's textured gauge through renderBattlerStatusGauge at (anchorX + 6,
 * anchorY + 0xA) with the current panel object bytes +0x0B/+0x0D as the two gauge
 * widths, otherwise it blanks the numeric field through drawDecimalGlyphRun at
 * (anchorX + 0x24, anchorY + 0xC), and it then always draws the record text pointer
 * at +0x74 through drawStyledTextRun at (anchorX + 4, anchorY + 3). Finally it outlines
 * the box from (anchorX + 2, anchorY + 2) through (anchorX + 0x49, anchorY + 0x12): the top
 * and left edges as texture-page-1 sprite prims in that palette colour and the
 * right and bottom edges as flat line prims in the same channels lowered by
 * 0x10 and clamped to 0 through 0xFF. Its only in-image caller, renderShadowedSlotStatus,
 * feeds it the active panel halfwords +0x04/+0x06 and panel byte +0x0A.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderShadowedBattlerStatus(s32 anchorX, s32 anchorY, s32 panelIndex) {
  s32 palette_offset;
  u16 palette;
  s16 red;
  s16 green;
  s16 blue;
  u8  index;
  s16 x;
  s16 y;

  x = anchorX;
  y = anchorY;
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, GetTPage(0, 0, 0x3c0, 0), 0);
  index = panelIndex - 3;
  appendRenderPrim(1, 0x0c);
  palette_offset = ((clutBank * 2) + 1) * 32;
  palette = *(u16*)(PSX_PTR(u8, 0x80033A08u) + palette_offset);
  red = (palette & 0x1f) << 3;
  green = (palette >> 2) & 0xf8;
  blue = (palette >> 7) & 0xf8;
  drawTableTilePrim((s16)(x + 4), (s16)(y + 8), 8, 1);
  drawQuadTemplateColor((s16)(x + 4), (s16)(y + 6), 2, 1);
  drawQuadTemplateColor((s16)(x + 4), (s16)(y + 0x19), 3, 1);
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, GetTPage(0, 1, 0x3c0, 0), 0);
  appendRenderPrim(1, 0x0c);
  drawTableTilePrim(x, (s16)(y + 2), 8, 0);
  drawColorTilePrim((s16)(x + 6), (s16)(y + 0xb), 9, 0, 0);
  drawQuadTemplateColor(x, y, 2, 0);
  drawQuadTemplateColor(x, (s16)(y + 0x13), 3, 0);
  if (enemyStatusModeTable[index * 0x118] == 1) {
    renderBattlerStatusGauge((s16)(x + 6), (s16)(y + 0xa),
                              ((u8*)battlePanelRoot)[0xb], ((u8*)battlePanelRoot)[0xd], 1);
  } else {
    drawDecimalGlyphRun((s16)(x + 0x24), (s16)(y + 0xc), 0, 0xffff);
  }
  drawStyledTextRun((s16)(x + 4), (s16)(y + 3), 0, 8,
                &enemyRecordNameTable[index * 0x118]);
  drawSpriteAbrFull((s16)(x + 2), (s16)(y + 2), (s16)(x + 0x49),
                       (s16)(y + 2), red, green, blue);
  drawSpriteAbrFull((s16)(x + 2), (s16)(y + 3), (s16)(x + 2),
                       (s16)(y + 0x12), red, green, blue);
  red -= 0x10;
  green -= 0x10;
  blue -= 0x10;
  red = red < 0 ? 0 : red < 0x100 ? red : 0xff;
  green = green < 0 ? 0 : green < 0x100 ? green : 0xff;
  blue = blue < 0 ? 0 : blue < 0x100 ? blue : 0xff;
  drawFlatLinePrim((s16)(x + 0x49), (s16)(y + 2), (s16)(x + 0x49),
                   (s16)(y + 0x12), red, green, blue);
  drawFlatLinePrim((s16)(x + 2), (s16)(y + 0x12), (s16)(x + 0x49),
                   (s16)(y + 0x12), red, green, blue);
}
