#include "bof3/battle/battle03_internal.h"

/* @source 0x801D9C80
 * @behavior Emits one colored tile primitive at the current primitive cursor:
 * the tile dimensions come from the 2-entry row of tileDimensions selected by the
 * low byte of dimensionIndex. The low byte of mode selects the palette entry
 * within clutBank and controls semi-transparency.
 * @status exact
 * @match 100.00
 * @residual none
 */
void drawTableTilePrim(s16 x, s16 y, s32 dimensionIndex, s32 mode) {
  TILE* tile;
  s8* paletteBank;
  s32 paletteOffset;
  u8 row;
  u8 semiTrans;

  row = dimensionIndex;
  semiTrans = mode;
  tile = (TILE*)g_PrimCursor;
  SetTile(tile);
  tile->x0 = x;
  tile->y0 = y;
  tile->w = tileDimensions[row][0];
  tile->h = tileDimensions[row][1];
  paletteBank = &clutBank;
  paletteOffset = (*paletteBank * 2 + semiTrans) * 32;
  tile->r0 = (*(u16*)(PSX_PTR(u8, 0x80033A08u) + paletteOffset) & 0x1f) * 8;
  paletteOffset = (*paletteBank * 2 + semiTrans) * 32;
  tile->g0 = (*(u16*)(PSX_PTR(u8, 0x80033A08u) + paletteOffset) >> 2) & 0xf8;
  paletteOffset = (*paletteBank * 2 + semiTrans) * 32;
  tile->b0 = (*(u16*)(PSX_PTR(u8, 0x80033A08u) + paletteOffset) >> 7) & 0xf8;

  SetSemiTrans(tile, semiTrans);
  appendRenderPrim(1, 0x10);
}
