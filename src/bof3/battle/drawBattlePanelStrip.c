#include "bof3/battle/battle03_internal.h"

/* @source 0x801D7EB0
 * @behavior Draws the wide battle panel strip at the anchor (arg0, arg1): opens
 * the 0x3C0-texture draw mode, emits the 0x118 x 0x0F panel tile (tileDimensions row
 * 3) at (arg0, arg1 + 2) and the two quadrangle caps from quadCornerOffsets rows 8 and
 * 9 at (arg0, arg1) and (arg0, arg1 + 0x11), then outlines the rectangle inset
 * to (arg0 + 2, arg1 + 2) through (arg0 + 0x115, arg1 + 0x10) with four
 * semi-transparent sprite prims: the top and left edges from texture page 1 and
 * the right and bottom edges from texture page 0. The red/green/blue channels
 * come from palette entry 1 of the CLUT bank byte D_80144952. The twin at
 * 0x801D8090 draws the same strip 0x45 wide from tile row 6 and quad rows 4
 * and 5.
 * @status exact
 * @match 100.00
 * @residual none
 */
void drawBattlePanelStrip(s32 arg0, s32 arg1) {
  s32 palette_offset;
  u16 palette;
  s32 red;
  s32 green;
  s32 blue;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, GetTPage(0, 0, 0x3c0, 0), 0);
  appendRenderPrim(1, 0x0c);
  palette_offset = ((D_80144952 * 2) + 1) * 32;
  palette = *(u16*)(PSX_PTR(u8, 0x80033A08u) + palette_offset);
  red = (palette & 0x1f) << 3;
  green = (palette >> 2) & 0xf8;
  blue = (palette >> 7) & 0xf8;
  drawTableTilePrim((s16)arg0, (s16)(arg1 + 2), 3, 1);
  drawQuadTemplateColor((s16)arg0, (s16)arg1, 8, 1);
  drawQuadTemplateColor((s16)arg0, (s16)(arg1 + 0x11), 9, 1);
  drawSpriteAbrFull((s16)(arg0 + 2), (s16)(arg1 + 2), (s16)(arg0 + 0x115),
                       (s16)(arg1 + 2), red, green, blue);
  drawSpriteAbrFull((s16)(arg0 + 2), (s16)(arg1 + 3), (s16)(arg0 + 2),
                       (s16)(arg1 + 0x10), red, green, blue);
  drawSpriteAbrHalf((s16)(arg0 + 0x115), (s16)(arg1 + 2),
                       (s16)(arg0 + 0x115), (s16)(arg1 + 0x10), red, green,
                       blue);
  drawSpriteAbrHalf((s16)(arg0 + 2), (s16)(arg1 + 0x10),
                       (s16)(arg0 + 0x115), (s16)(arg1 + 0x10), red, green,
                       blue);
}
