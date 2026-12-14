#include "bof3/battle/battle03_internal.h"

/* @source 0x801D8270
 * @behavior Draws the narrow battle message-panel strip at the anchor
 * (arg0, arg1): opens the 0x3C0-texture draw mode, emits the panel tile
 * tileDimensions row 0x0A at (arg0, arg1 + 2) and the two quadrangle caps from
 * quadCornerOffsets rows 6 and 7 at (arg0, arg1) and (arg0, arg1 + 0x11), then
 * outlines the rectangle inset to (arg0 + 2, arg1 + 2) through
 * (arg0 + 0x65, arg1 + 0x10) with four semi-transparent sprite prims: the top
 * and left edges from texture page 1 and the right and bottom edges from
 * texture page 0. The red/green/blue channels come from palette entry 1 of the
 * CLUT bank byte D_80144952. The only caller, renderSlotMessagePanel, frames one battle
 * panel message row with it, anchored 0x10 left of the panel halfword +0x04.
 * Its twins draw the same outline wider: 0x801D7EB0 spans 0x113 from tile row
 * 3 and quad rows 8/9, and 0x801D8090 spans 0x43 from tile row 6 and quad rows
 * 4/5.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderBattlePanelMessage(s32 arg0, s32 arg1) {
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
  drawTableTilePrim((s16)arg0, (s16)(arg1 + 2), 0x0a, 1);
  drawQuadTemplateColor((s16)arg0, (s16)arg1, 6, 1);
  drawQuadTemplateColor((s16)arg0, (s16)(arg1 + 0x11), 7, 1);
  drawSpriteAbrFull((s16)(arg0 + 2), (s16)(arg1 + 2), (s16)(arg0 + 0x65),
                       (s16)(arg1 + 2), red, green, blue);
  drawSpriteAbrFull((s16)(arg0 + 2), (s16)(arg1 + 3), (s16)(arg0 + 2),
                       (s16)(arg1 + 0x10), red, green, blue);
  drawSpriteAbrHalf((s16)(arg0 + 0x65), (s16)(arg1 + 2),
                       (s16)(arg0 + 0x65), (s16)(arg1 + 0x10), red, green,
                       blue);
  drawSpriteAbrHalf((s16)(arg0 + 2), (s16)(arg1 + 0x10),
                       (s16)(arg0 + 0x65), (s16)(arg1 + 0x10), red, green,
                       blue);
}
