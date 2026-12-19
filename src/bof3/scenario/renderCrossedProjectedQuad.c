#include "bof3/bof3.h"
#include "gpu/prim.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

void func_8017A9A4(void* arg0);
void func_801AFF04(const void* arg0, void* arg1);
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3);

/* @source 0x801F92F0
 * @behavior Draws one flat quad from the two three-word vectors passed in $a0
 * and $a1. It seeds the primitive at g_PrimCursor through func_8017A9A4 and
 * clears its semi-transparency, projects the sum of the two vectors into the
 * first vertex pair, then uses bit 0 of work byte 6 to choose between mixed
 * sign combinations of the two vectors for the second and third vertices and
 * projects the difference into the fourth vertex pair. It sets the primitive's
 * red, green and blue bytes to 0xFF and links it through linkGridPrimitive with the
 * first vector words, kind 0 and the 0x18-byte POLY_F4 size. It takes the two
 * input vectors, returns nothing and its 0x40-byte frame keeps $ra and $s0-$s2
 * across the calls plus a 0x10-byte unused local region.
 *
 * Evidence: the two pointer arguments are the work pointers 0x34 and 0x0C
 * handed by the lifted handlers advanceWorkTripleRender (0x801F8BC4) and
 * subtractWorkTripleRender (0x801F8F4C); func_8017A9A4 sits at the SetPolyF4
 * slot before SetPolyFT4, and each func_801AFF04 call writes its projected
 * screen pair directly into one of the four POLY_F4 vertex pairs as the exact
 * sibling renderCrossedProjectedLines (0x801F9020) does. The second and third
 * projections repeat the z vector assignment inside both branch arms exactly
 * as that sibling's exact C source does, which reproduces this span's join
 * block instruction order and two load-delay nops.
 * Levers: the data lever is ineligible because the span opens on its own
 * prologue, closes on jr $ra and holds no data blob; the carve lever is
 * ineligible because 0x801F92F0 is one declared row ending at the next
 * declared entry 0x801F9500; the clone lever is ineligible because no
 * byte-identical twin exists.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderCrossedProjectedQuad(u8* arg0, u8* arg1) {
  VECTOR point;
  u16 unused[8];
  POLY_F4* prim;
  u8* p1;
  u8* p2;

  p1 = arg0;
  p2 = arg1;
  prim = (POLY_F4*)g_PrimCursor;
  func_8017A9A4(prim);
  SetSemiTrans(prim, 0);
  point.vx = *(s32*)(p1 + 0) + *(s32*)(p2 + 0);
  point.vy = *(s32*)(p1 + 4) + *(s32*)(p2 + 4);
  point.vz = *(s32*)(p1 + 8) + *(s32*)(p2 + 8);
  func_801AFF04(&point, &prim->x0);
  if (!(scratchpadWorkPointer[6] & 1)) {
    point.vx = *(s32*)(p1 + 0) - *(s32*)(p2 + 0);
    point.vy = *(s32*)(p1 + 4) + *(s32*)(p2 + 4);
    point.vz = *(s32*)(p1 + 8) + *(s32*)(p2 + 8);
  } else {
    point.vx = *(s32*)(p1 + 0) + *(s32*)(p2 + 0);
    point.vy = *(s32*)(p1 + 4) - *(s32*)(p2 + 4);
    point.vz = *(s32*)(p1 + 8) + *(s32*)(p2 + 8);
  }
  func_801AFF04(&point, &prim->x1);
  if (!(scratchpadWorkPointer[6] & 1)) {
    point.vx = *(s32*)(p1 + 0) + *(s32*)(p2 + 0);
    point.vy = *(s32*)(p1 + 4) - *(s32*)(p2 + 4);
    point.vz = *(s32*)(p1 + 8) - *(s32*)(p2 + 8);
  } else {
    point.vx = *(s32*)(p1 + 0) - *(s32*)(p2 + 0);
    point.vy = *(s32*)(p1 + 4) + *(s32*)(p2 + 4);
    point.vz = *(s32*)(p1 + 8) - *(s32*)(p2 + 8);
  }
  func_801AFF04(&point, &prim->x2);
  point.vx = *(s32*)(p1 + 0) - *(s32*)(p2 + 0);
  point.vy = *(s32*)(p1 + 4) - *(s32*)(p2 + 4);
  point.vz = *(s32*)(p1 + 8) - *(s32*)(p2 + 8);
  func_801AFF04(&point, &prim->x3);
  prim->r0 = 0xFF;
  prim->g0 = 0xFF;
  prim->b0 = 0xFF;
  linkGridPrimitive(*(s32*)(p1 + 0), *(s32*)(p1 + 4), 0, 0x18);
}
