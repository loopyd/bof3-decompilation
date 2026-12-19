#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-object pointer cell shared by this overlay's step handlers.
 * The body re-reads the cell for each of the three tile colour channels, so
 * every channel comes from the record published at that point.
 * @source 0x1F800044 @kind data
 */
extern u8* D_1F800044;

s32 GetGraphType(void);

/* @source 0x801F2ED8
 * @behavior Draws the full-screen tint tile of this overlay. Selects the
 *           texture page from GetGraphType, using 0x10F when the graph type
 *           equals 1 or 2 and 0x4F otherwise, installs it through SetDrawMode
 *           on g_PrimCursor with dfe 0 and dtd 1, queues the 0xC-byte mode
 *           primitive through GpuAppendPrim at ordering-table index 5, then
 *           builds a 320x240 TILE at the screen origin whose red, green and
 *           blue channels come from the scratchpad work object bytes +0x5D,
 *           +0x5E and +0x5F read through the pointer cell at 0x1F800044, marks
 *           it semi-transparent, disables shading through SetShadeTex and
 *           queues the 0x10-byte tile primitive at the same ordering-table
 *           index. Takes no arguments and returns nothing; the 0x20-byte frame
 *           keeps $ra and $s0.
 *
 *           Name and shape evidence: the exact sibling body
 *           renderFullscreenTintTile at 0x801F3438 of emi/world04/area175/13
 *           (src/bof3/world/renderFullscreenTintTile.c) is word for word the
 *           same 0xF4-byte span apart from the two ordering-table index
 *           immediates, 5 here against 2 there, so this body takes that role
 *           spelling and its own passed constant from this payload. Data and
 *           carve levers are ineligible: the row opens on its own prologue and
 *           closes on jr $ra at the next declared entry. Clone is ineligible
 *           because the two spans are not byte-identical.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderFullscreenTintTile(void) {
  TILE* tile;
  s32 tpage;

  if (GetGraphType() == 1) {
    tpage = 0x10F;
  } else if (GetGraphType() == 2) {
    tpage = 0x10F;
  } else {
    tpage = 0x4F;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, tpage, 0);
  GpuAppendPrim(5u, 0x0Cu);
  tile = (TILE*)g_PrimCursor;
  SetTile(tile);
  tile->r0 = D_1F800044[0x5D];
  tile->g0 = D_1F800044[0x5E];
  tile->b0 = D_1F800044[0x5F];
  tile->w = 0x140;
  tile->x0 = 0;
  tile->y0 = 0;
  tile->h = 0xF0;
  SetSemiTrans(tile, 1);
  SetShadeTex(tile, 0);
  GpuAppendPrim(5u, 0x10u);
}
