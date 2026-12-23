#include "bof3/battle/battle03_internal.h"

/* @source 0x801D9DBC
 * @behavior Appends a tile at (x, y) with dimensions from tileDimensions[tileIndex].
 * Expands the three 5-bit color channels and sets the semi-transparency flag.
 * @status exact
 * @match 100.00
 * @residual none
 */
void drawColorTilePrim(s16 x, s16 y, u8 tileIndex, s32 packedColor, u8 semiTrans) {
  TILE* tile;
  u16 color;

  color = packedColor;
  tile = (TILE*)g_PrimCursor;
  SetTile(tile);
  tile->x0 = x;
  tile->y0 = y;
  tile->w = tileDimensions[tileIndex][0];
  tile->h = tileDimensions[tileIndex][1];
  tile->r0 = (color >> 7) & 0xF8;
  tile->g0 = (color >> 2) & 0xF8;
  tile->b0 = (packedColor & 0x1F) << 3;
  SetSemiTrans(tile, semiTrans);
  appendRenderPrim(1, 0x10);
}
