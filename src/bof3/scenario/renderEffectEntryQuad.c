#include "bof3/bof3.h"
#include "gpu/prim.h"

void func_8017A9A4(void* arg0);
void func_801AFF04(const void* arg0, void* arg1);
extern s32 sampleMapHeight(s32 x, s32 y);

/* @source 0x801F9A80
 * @behavior Draws one flat semi-transparent quad for the effect record in $a0:
 * it seeds the primitive at g_PrimCursor through func_8017A9A4 and marks it
 * semi-transparent, projects the record's word pair at offsets 4 and 8 with its
 * word at 0x0C plus (record word 0x14 << 8) as depth through func_801AFF04, and
 * fills the first two quad vertices with the projected pair offset by -1 and +1
 * in x. It then rebuilds the point with the record word at 0x0C minus (word
 * 0x14 << 8), clamped to the floor word at 0x1C, projecting it into the last
 * two vertices offset by -1 and +1 in x; it returns 1 when the clamp fired and 0
 * otherwise. Both vertices carry 0x40 grey and the packet is appended through
 * GpuAppendPrim with class 1 and the 0x18-byte POLY_F4 size. Its 0x38-byte
 * frame keeps $ra and $s0-$s2 plus the local point and screen pair.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 renderEffectEntryQuad(u8* record) {
  POLY_F4* prim;
  s32 point[3];
  u16 screen[4];
  s32 clamped;

  prim = (POLY_F4*)g_PrimCursor;
  func_8017A9A4(prim);
  SetSemiTrans(prim, 1);
  point[0] = *(s32*)(record + 4);
  point[1] = *(s32*)(record + 8);
  point[2] = *(s32*)(record + 0x0C) + (*(s32*)(record + 0x14) << 8);
  func_801AFF04(point, screen);
  prim->x0 = screen[0] - 1;
  prim->y0 = screen[1];
  prim->x1 = screen[0] + 1;
  prim->y1 = screen[1];
  point[0] = *(s32*)(record + 4);
  point[1] = *(s32*)(record + 8);
  point[2] = *(s32*)(record + 0x0C) - (*(s32*)(record + 0x14) << 8);
  clamped = 0;
  if (point[2] < *(s32*)(record + 0x1C)) {
    point[2] = *(s32*)(record + 0x1C);
    clamped = 1;
  }
  func_801AFF04(point, screen);
  prim->x2 = screen[0] - 1;
  prim->y2 = screen[1];
  prim->x3 = screen[0] + 1;
  prim->y3 = screen[1];
  prim->r0 = 0x40;
  prim->g0 = 0x40;
  prim->b0 = 0x40;
  GpuAppendPrim(1, 0x18);
  return clamped;
}
