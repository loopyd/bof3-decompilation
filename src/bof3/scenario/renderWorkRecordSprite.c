#include "bof3/bof3.h"
#include "gpu/prim.h"

void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */
void func_801AFF04(const void* arg0, void* arg1);
void func_801AFFD8(const void* arg0, void* arg1, void* arg2);

typedef struct RenderWorkRecordSpriteScreen {
  u16 x;
  u16 y;
  u16 unk_04;
  u16 unk_06;
} RenderWorkRecordSpriteScreen;

/* @source 0x801F7CF0
 * @behavior Per-record translucent sprite emitter of the 0x80-entry,
 *           0x28-byte-stride work table at 0x800E4800, called with the entry
 *           base by stepClampHeightDecay (0x801F7EC0) for every entry whose
 *           claim byte at +0x25 is non-zero. It arms the draw mode through
 *           GetTPage(0, 1, 0x2C0, 0x100), SetDrawMode on g_PrimCursor with
 *           both dither fields clear, and linkGridPrimitive(entry words +0x00 and
 *           +0x04, 1, 0xC), then seeds the primitive cursor as a POLY_FT4 with
 *           SetPolyFT4 and SetSemiTrans(prim, 1). It writes the entry word at
 *           +0x20 shifted right by 6 into the first halfword of a local screen
 *           pair, copies the leading four entry words as a VECTOR, shifts that
 *           point third word left by 8, converts the size pair through
 *           func_801AFFD8 and projects the point through func_801AFF04 into the
 *           first screen entry. The four quad vertices take the projected pair
 *           plus and minus the converted size halfword on both axes (near x and
 *           near y subtract it, far x and far y add it, with the two x corners
 *           and two y corners repeating each value), the texel cell is 0x20 by
 *           0x20 at (0xE0, 0x30) through setUVWH, the CLUT is GetClut(0xA0,
 *           0x1E3), the texture page is GetTPage(0, 1, 0x2C0, 0x100), and the
 *           three colour bytes each reload the entry byte at +0x24. It closes
 *           by queueing the 0x28-byte primitive through linkGridPrimitive with the
 *           entry words +0x00 and +0x04, kind 1 and size 0x28. The 0x68-byte
 *           frame holds saved $s0-$s2 and $ra above the accessed locals; the
 *           0x20 unaccessed bytes between the point and the saved registers are
 *           restored by frame_reserve, matching the original frame extent.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderWorkRecordSprite(u8* record) {
  RenderWorkRecordSpriteScreen screen[2];
  VECTOR point;
  u8 frame_reserve[0x20];
  POLY_FT4* prim;
  u16 edge_xm;
  u16 edge_xp;
  u16 edge_ym;
  u16 edge_yp;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0,
      GetTPage(0, 1, 0x2C0, 0x100), 0);
  linkGridPrimitive(*(s32*)(record + 0), *(s32*)(record + 4), 1, 0xC);
  prim = (POLY_FT4*)g_PrimCursor;
  SetPolyFT4(prim);
  SetSemiTrans(prim, 1);
  screen[0].x = (u16)(*(u32*)(record + 0x20) >> 6);
  point = *(VECTOR*)record;
  point.vz <<= 8;
  func_801AFFD8(&point, &screen[0], &screen[1]);
  func_801AFF04(&point, &screen[0]);
  edge_xm = screen[0].x - screen[1].x;
  prim->x2 = edge_xm;
  prim->x0 = edge_xm;
  edge_xp = screen[0].x + screen[1].x;
  prim->x3 = edge_xp;
  prim->x1 = edge_xp;
  edge_ym = screen[0].y - screen[1].x;
  prim->y1 = edge_ym;
  prim->y0 = edge_ym;
  edge_yp = screen[0].y + screen[1].x;
  prim->y3 = edge_yp;
  prim->y2 = edge_yp;
  prim->clut = GetClut(0xA0, 0x1E3);
  prim->tpage = GetTPage(0, 1, 0x2C0, 0x100);
  setUVWH(prim, 0xE0, 0x30, 0x1F, 0x1F);
  prim->r0 = record[0x24];
  prim->g0 = record[0x24];
  prim->b0 = record[0x24];
  linkGridPrimitive(*(s32*)(record + 0), *(s32*)(record + 4), 1, 0x28);
}
