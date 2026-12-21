#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

void func_801AFF04(const void *arg0, void *arg1);
void func_801AFFD8(const void *arg0, void *arg1, void *arg2);

typedef struct {
  u16 x;
  u16 y;
  u16 unk_04;
  u16 unk_06;
} ScreenPoint;

/* Work record of the 0x10-entry, 0x28-byte-stride table at 0x800E4800. This
 * drawer reads the size halfword at +0x24, the channel flag byte at +0x26 and
 * the colour byte at +0x03, and projects the vector starting at +0x04. */
/* @source 0x801170D8
 * @behavior Renderer of this overlay's work-record pass: seeds the shared
 * primitive cursor g_PrimCursor as a translucent textured quad with SetPolyFT4
 * and SetSemiTrans(..., 1), projects the record vector at +0x04 into the first
 * local screen point through func_801AFF04, fills the second screen point's
 * halfword pair with two reloads of the record size halfword at +0x24 and
 * converts that pair in place through func_801AFFD8. It then writes the quad
 * vertices around the projected point: the near edges subtract half the signed
 * size halfword and the far edges add the unsigned size halfword, with y1
 * repeating the near y edge. setUVWH textures the quad with one 32x32 cell at
 * (0xE0, 0x30), clut comes from GetClut(0x50, 0x1E3), tpage from
 * GetTPage(0, 1, 0x2C0, 0x100), and each color byte takes the record byte at
 * +0x03 when its bit of the record byte at +0x26 is set (0x04 red, 0x02 green,
 * 0x01 blue), otherwise zero. GpuAppendPrim submits the 0x28-byte packet at
 * ordering-table slot 2. Takes the record pointer in $a0, returns nothing, and
 * its 0x30-byte frame holds the two 8-byte screen points at +0x10 and +0x18
 * plus the saved $s0 to $s2 and $ra.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderTintedRecordQuad(u8 *arg0) {
  ScreenPoint screen[2];
  u8 *object;
  POLY_FT4 *prim;
  u16 size;
  u8 flag;
  u8 red;
  u8 green;
  u8 blue;

  object = (u8 *)arg0 + 4;
  prim = (POLY_FT4 *)g_PrimCursor;
  SetPolyFT4(prim);
  SetSemiTrans(prim, 1);

  func_801AFF04(object, &screen[0]);
  size = *(u16 *)(arg0 + 0x24);
  screen[1].x = size;
  size = *(u16 *)(arg0 + 0x24);
  screen[1].y = size;
  func_801AFFD8(object, &screen[1], &screen[1]);

  prim->x0 = screen[0].x - ((s16)screen[1].x >> 1);
  prim->y0 = screen[0].y - ((s16)screen[1].y >> 1);
  prim->x1 = (screen[0].x - ((s16)screen[1].x >> 1)) + screen[1].x;
  prim->y1 = screen[0].y - ((s16)screen[1].y >> 1);
  prim->x2 = screen[0].x - ((s16)screen[1].x >> 1);
  prim->y2 = (screen[0].y - ((s16)screen[1].y >> 1)) + screen[1].y;
  prim->x3 = (screen[0].x - ((s16)screen[1].x >> 1)) + screen[1].x;
  prim->y3 = (screen[0].y - ((s16)screen[1].y >> 1)) + screen[1].y;

  setUVWH(prim, 0xE0, 0x30, 0x1F, 0x1F);
  prim->clut = GetClut(0x50, 0x1E3);
  prim->tpage = GetTPage(0, 1, 0x2C0, 0x100);

  flag = arg0[0x26];
  red = (flag & 4) != 0 ? arg0[3] : 0;
  green = (flag & 2) != 0 ? arg0[3] : 0;
  blue = (flag & 1) != 0 ? arg0[3] : 0;
  prim->r0 = red;
  prim->g0 = green;
  prim->b0 = blue;
  GpuAppendPrim(2, 0x28);
}
