#include "bof3/bof3.h"
#include "gpu/prim.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

void func_8017A9A4(void* arg0);
void func_801AFF04(const void* arg0, void* arg1);
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 @kind function */

/* @source 0x801F9A20
 * @behavior Arms a draw mode through GetTPage(0, 0, 0x3C0, 0) and links a
 * 0xC-byte draw-mode packet at the two vector addresses passed in $a0 and $a1,
 * then draws one semi-transparent flat quad. It seeds the primitive at
 * g_PrimCursor through func_8017A9A4, marks it semi-transparent, projects the
 * sum of the two vectors into the first vertex pair, uses bit 0 of work byte 6
 * to choose the mixed sign combination of the second vertex, the opposite
 * combination of the third vertex and finally projects the difference into the
 * fourth vertex. It sets the red byte to 0x80 when bit 1 of work byte 6 is set
 * and the green byte to 0x80 otherwise, zeroes the blue byte and links the
 * 0x18-byte POLY_F4 through linkGridPrimitive with the first vector words, kind 0.
 * It takes the two input vectors, returns nothing and its 0x58-byte frame keeps
 * $ra and $s0-$s2 across the calls, the fifth SetDrawMode argument at sp+0x10,
 * the point at sp+0x18 and a 0x20-byte unused local region.
 *
 * Evidence: the two pointer arguments are the work pointers 0x34 and 0x0C
 * handed by the lifted handlers advanceWorkTripleRender (0x801F8BC4) and
 * subtractWorkTripleRender (0x801F8F4C), and the projection and colour layout
 * mirror the exact sibling renderCrossedTintedQuad (0x801F97CC) without its
 * z bias but with the leading draw-mode packet as the exact sibling
 * renderLineQuadsBetween (0x801F4798) builds one. The z assignment is repeated
 * inside each branch arm to reproduce the join-block load-delay nops.
 * Levers: the data lever is ineligible because the span opens on its own
 * prologue, closes on jr $ra and holds no data blob; the carve lever is
 * ineligible because 0x801F9A20 is one declared row ending at the next
 * declared data entry 0x801F9CAC; the clone lever is ineligible because no
 * byte-identical twin exists.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderCrossedTintQuad(u8* arg0, u8* arg1) {
  VECTOR point;
  u8 unused[0x20];
  POLY_F4* prim;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(0, 0, 0x3C0, 0), 0);
  linkGridPrimitive(*(s32*)(arg0 + 0), *(s32*)(arg0 + 4), 0, 0xC);
  prim = (POLY_F4*)g_PrimCursor;
  func_8017A9A4(prim);
  SetSemiTrans(prim, 1);
  point.vx = *(s32*)(arg0 + 0) + *(s32*)(arg1 + 0);
  point.vy = *(s32*)(arg0 + 4) + *(s32*)(arg1 + 4);
  point.vz = *(s32*)(arg0 + 8) + *(s32*)(arg1 + 8);
  func_801AFF04(&point, &prim->x0);
  if (!(scratchpadWorkPointer[6] & 1)) {
    point.vx = *(s32*)(arg0 + 0) - *(s32*)(arg1 + 0);
    point.vy = *(s32*)(arg0 + 4) + *(s32*)(arg1 + 4);
    point.vz = *(s32*)(arg0 + 8) + *(s32*)(arg1 + 8);
  } else {
    point.vx = *(s32*)(arg0 + 0) + *(s32*)(arg1 + 0);
    point.vy = *(s32*)(arg0 + 4) - *(s32*)(arg1 + 4);
    point.vz = *(s32*)(arg0 + 8) + *(s32*)(arg1 + 8);
  }
  func_801AFF04(&point, &prim->x1);
  if (!(scratchpadWorkPointer[6] & 1)) {
    point.vx = *(s32*)(arg0 + 0) + *(s32*)(arg1 + 0);
    point.vy = *(s32*)(arg0 + 4) - *(s32*)(arg1 + 4);
    point.vz = *(s32*)(arg0 + 8) - *(s32*)(arg1 + 8);
  } else {
    point.vx = *(s32*)(arg0 + 0) - *(s32*)(arg1 + 0);
    point.vy = *(s32*)(arg0 + 4) + *(s32*)(arg1 + 4);
    point.vz = *(s32*)(arg0 + 8) - *(s32*)(arg1 + 8);
  }
  func_801AFF04(&point, &prim->x2);
  point.vx = *(s32*)(arg0 + 0) - *(s32*)(arg1 + 0);
  point.vy = *(s32*)(arg0 + 4) - *(s32*)(arg1 + 4);
  point.vz = *(s32*)(arg0 + 8) - *(s32*)(arg1 + 8);
  func_801AFF04(&point, &prim->x3);
  prim->r0 = (scratchpadWorkPointer[6] & 2) ? 0x80 : 0;
  prim->g0 = (scratchpadWorkPointer[6] & 2) ? 0 : 0x80;
  prim->b0 = 0;
  linkGridPrimitive(*(s32*)(arg0 + 0), *(s32*)(arg0 + 4), 0, 0x18);
}
