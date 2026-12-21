#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* @source 0x801F4060
 * @behavior Overlay full-screen semi-transparent shade tile: clamps the signed
 *           shade argument into 0x00..0xFF, negative to zero and anything from
 *           0x100 to 0xFF, requests the texture page
 *           GetTPage(0, 1, 0x380, 0x100), arms the draw mode on g_PrimCursor
 *           with dithering off and frame-buffer dithering on, queues the
 *           0xC-byte draw-mode primitive at ordering-table index 1 through
 *           GpuAppendPrim, builds the full-screen 320x240 TILE at the screen
 *           origin whose red, green and blue channels all take the clamped
 *           shade, marks it semi-transparent and queues the 0x10-byte primitive
 *           at the same ordering-table index. Takes the shade as its only
 *           argument and returns nothing; its 0x28-byte frame keeps $ra and $s1.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderClampedShadeTile(s16 arg0) {
  TILE* tile;
  u8 colour;

  if (arg0 < 0) {
    colour = 0;
  } else {
    colour = arg0;
    if (arg0 >= 0x100) {
      colour = 0xFF;
    }
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(0, 1, 0x380, 0x100), 0);
  GpuAppendPrim(1u, 0x0cu);
  tile = (TILE*)g_PrimCursor;
  SetTile(tile);
  SetSemiTrans(tile, 1);
  tile->w = 0x140;
  tile->x0 = 0;
  tile->y0 = 0;
  tile->h = 0xF0;
  tile->r0 = colour;
  tile->g0 = colour;
  tile->b0 = colour;
  GpuAppendPrim(1u, 0x10u);
}
