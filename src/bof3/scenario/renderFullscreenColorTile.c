#include "bof3/bof3.h"
#include "gpu/prim.h"

/* @source 0x801F8804
 * @behavior Draws a full-screen semi-transparent color tile: it selects the
 * drawing mode for texture page GetTPage(0, 2, 0x3C0, 0), queues the 0x0C-byte
 * mode primitive on order-table head 1 through GpuAppendPrim, then builds a
 * 320x240 TILE at the screen origin at the primitive cursor, marks it
 * semi-transparent, fills its red, green and blue channels with the low byte
 * of the received argument and queues the 0x10-byte primitive on the same
 * head. It takes one color byte in $a0, returns nothing, and its 0x28-byte
 * frame keeps $ra, $s0 and $s1.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderFullscreenColorTile(u8 color) {
  TILE* tile;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(0, 2, 0x3C0, 0), 0);
  GpuAppendPrim(1, 0xC);
  tile = (TILE*)g_PrimCursor;
  SetTile(tile);
  SetSemiTrans(tile, 1);
  tile->w = 0x140;
  tile->x0 = 0;
  tile->y0 = 0;
  tile->h = 0xF0;
  tile->r0 = color;
  tile->g0 = color;
  tile->b0 = color;
  GpuAppendPrim(1, 0x10);
}
