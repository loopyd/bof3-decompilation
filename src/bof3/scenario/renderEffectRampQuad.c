#include "bof3/bof3.h"
#include "gpu/prim.h"

void func_801AFF04(const void* arg0, void* arg1);
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* @source 0x801F97E0
 * @behavior Effect ramp quad emitter for the record in $a0. It projects the
 * record position words at 0, 4 and 8 with the x and y words offset by
 * (mathCosineFixed(0) << 5) and (mathSineFixed(0) << 5) through func_801AFF04
 * into a local screen pair, projects the same point with z raised by 0x7000000
 * into a second pair, and clamps the record halfword at 0x10 to 0xFF as the
 * initial vertex tint. It then runs thirty-two passes advancing the phase by
 * 0x80 each time (first phase 0x80): each pass re-arms the sprite draw mode
 * with GetTPage(0, 1, 0x3C0, 0), SetDrawMode and linkGridPrimitive at the current
 * point, emits a semi-transparent POLY_G4 whose first two vertices repeat the
 * saved pair and whose last two repeat the freshly projected current point and
 * raised-z point, tints the first two vertices with the carried color byte and
 * the last two with ((color_scale * record[0x10] & 0xFFFF) >> 7) clamped to
 * 0xFF after stepping color_scale by -4 while the pass index is 4..19 and by +4
 * otherwise, lowers the saved pair to the current point pair, and links the
 * 0x24-byte packet with linkGridPrimitive. Takes the record pointer in $a0, leaves
 * no defined return value, and its 0x78-byte frame keeps $ra and $s0-$s6 plus
 * the local point and two screen pairs.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 renderEffectRampQuad(u8* record) {
  u16 screenA[4];
  u16 screenB[4];
  s32 point[3];
  POLY_G4* prim;
  u32 color;
  s32 color_scale;
  s32 phase;
  s8 i;
  u16 tpage;
  /* Frame reservation only: the original owns 0x20 bytes of stack that no
   * instruction touches, so no use is made of this region. */
  u32 pad[8];

  phase = 0;
  point[0] = *(s32*)(record + 0) + (mathCosineFixed(phase) << 5);
  point[1] = *(s32*)(record + 4) + (mathSineFixed(0) << 5);
  point[2] = *(s32*)(record + 8);
  func_801AFF04(point, screenA);
  point[2] = *(s32*)(record + 8) + 0x7000000;
  func_801AFF04(point, screenB);
  color_scale = 0x80;
  color = *(u16*)(record + 0x10);
  if (color >= 0x100) {
    color = 0xFF;
  }
  i = 0;
  do {
    phase += 0x80;
    point[0] = *(s32*)(record + 0) +
               (mathCosineFixed((u16)phase) << 5);
    point[1] = *(s32*)(record + 4) +
               (mathSineFixed((u16)phase) << 5);
    point[2] = *(s32*)(record + 8);
    tpage = GetTPage(0, 1, 0x3C0, 0);
    SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, tpage, 0);
    linkGridPrimitive(point[0], point[1], 0, 0xC);
    prim = (POLY_G4*)g_PrimCursor;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);
    prim->x0 = screenA[0];
    prim->y0 = screenA[1];
    prim->x1 = screenB[0];
    prim->y1 = screenB[1];
    prim->r0 = color;
    prim->g0 = color;
    prim->b0 = color;
    prim->r1 = color;
    prim->g1 = color;
    prim->b1 = color;
    func_801AFF04(point, screenA);
    point[2] = *(s32*)(record + 8) + 0x7000000;
    func_801AFF04(point, screenB);
    prim->x2 = screenA[0];
    prim->y2 = screenA[1];
    prim->x3 = screenB[0];
    prim->y3 = screenB[1];
    if ((u8)(i - 4) >= 0x10) {
      color_scale += 4;
    } else {
      color_scale -= 4;
    }
    color = (s32)((((u32)(color_scale & 0xFF) * *(u16*)(record + 0x10)) &
                   0xFFFFu) >>
                  7);
    if (color >= 0x100) {
      color = 0xFF;
    }
    prim->r2 = color;
    prim->g2 = color;
    prim->b2 = color;
    prim->r3 = color;
    prim->g3 = color;
    prim->b3 = color;
    linkGridPrimitive(point[0], point[1], 0, 0x24);
    i++;
  } while (i < 0x20);
}
