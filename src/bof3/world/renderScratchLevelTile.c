#include "bof3/bof3.h"
#include "gpu/prim.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* @source 0x801F2DF4
 * @behavior Overlay semi-transparent full-screen tile: requests the texture page
 *           GetTPage(0, blend_rate & 0xFF, 0x3C0, 0), arms the draw mode on the
 *           primitive cursor g_PrimCursor with dithering off and frame-buffer
 *           dithering on, queues the 0xC-byte draw-mode primitive at
 *           ordering-table index 5 through GpuAppendPrim, builds the full-screen
 *           320x240 TILE at the screen origin whose red, green and blue channels
 *           are the work record's level bytes 0x5D, 0x5E and 0x5F read through
 *           the scratchpad pointer cell 0x1F800044, marks it semi-transparent
 *           with shading disabled and queues the 0x10-byte primitive at the same
 *           ordering-table index. Takes the blend rate as its only argument and
 *           returns nothing; its 0x20-byte frame keeps $ra and $s0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderScratchLevelTile(s32 arg0) {
  TILE* tile;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(0, arg0 & 0xFF, 0x3C0, 0), 0);
  GpuAppendPrim(5u, 0x0cu);
  tile = (TILE*)g_PrimCursor;
  SetTile(tile);
  tile->r0 = scratchpadWorkPointer[0x5D];
  tile->g0 = scratchpadWorkPointer[0x5E];
  tile->b0 = scratchpadWorkPointer[0x5F];
  tile->w = 0x140;
  tile->x0 = 0;
  tile->y0 = 0;
  tile->h = 0xF0;
  SetSemiTrans(tile, 1);
  SetShadeTex(tile, 0);
  GpuAppendPrim(5u, 0x10u);
}
