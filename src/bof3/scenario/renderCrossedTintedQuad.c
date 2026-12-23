#include "bof3/bof3.h"
#include "gpu/prim.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

void func_8017A9A4(void* arg0);
void func_801AFF04(const void* arg0, void* arg1);
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3);

/* @source 0x801F97CC
 * @behavior Draws one flat quad from the two three-word vectors passed in $a0
 * and $a1. It seeds the primitive at g_PrimCursor through func_8017A9A4 and
 * clears its semi-transparency, projects the sum of the two vectors into the
 * first vertex pair, then uses bit 0 of work byte 6 to choose between mixed
 * sign combinations for the second vertex, projects the sum with 0x100000
 * added to z into the third vertex and the fourth vertex from the opposite
 * mixed combination with the same z bias. It sets the red byte to 0x80 when
 * bit 1 of work byte 6 is set and the green byte to 0x80 otherwise, zeroes the
 * blue byte and links the primitive through linkGridPrimitive with the first
 * vector words, kind 0 and the 0x18-byte POLY_F4 size. It takes the two input
 * vectors, returns nothing and its 0x48-byte frame keeps $ra and $s0-$s3 across
 * the calls plus a 0x10-byte unused local region.
 *
 * Evidence: the two pointer arguments are the work pointers 0x34 and 0x00C
 * handed by advanceTripleRender-style callers, and the geometry mirrors the
 * exact sibling renderCrossedProjectedQuad (0x801F92F0) with an added 0x100000
 * z bias on the last two vertices and the bit-1 colour swap visible in the
 * two conditional 0x80 stores. The z assignment is repeated inside each branch
 * arm to reproduce the join-block load-delay nops as the sibling does.
 * Levers: the data lever is ineligible because the span opens on its own
 * prologue, closes on jr $ra and holds no data blob; the carve lever is
 * ineligible because 0x801F97CC is one declared row ending at the next
 * declared entry 0x801F9A20; the clone lever is ineligible because no
 * byte-identical twin exists.
 * @status partial
 * @match 98.66
 * @residual The blue clear and the link kind zero setup exchange load-delay slots at +0x1EC and +0x210.
 */
void renderCrossedTintedQuad(u8* arg0, u8* arg1) {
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
  point.vx = *(s32*)(p1 + 0) + *(s32*)(p2 + 0);
  point.vy = *(s32*)(p1 + 4) + *(s32*)(p2 + 4);
  point.vz = *(s32*)(p1 + 8) + *(s32*)(p2 + 8) + 0x100000;
  func_801AFF04(&point, &prim->x2);
  if (!(scratchpadWorkPointer[6] & 1)) {
    point.vx = *(s32*)(p1 + 0) - *(s32*)(p2 + 0);
    point.vy = *(s32*)(p1 + 4) + *(s32*)(p2 + 4);
    point.vz = *(s32*)(p1 + 8) + *(s32*)(p2 + 8) + 0x100000;
  } else {
    point.vx = *(s32*)(p1 + 0) + *(s32*)(p2 + 0);
    point.vy = *(s32*)(p1 + 4) - *(s32*)(p2 + 4);
    point.vz = *(s32*)(p1 + 8) + *(s32*)(p2 + 8) + 0x100000;
  }
  func_801AFF04(&point, &prim->x3);
  prim->r0 = (scratchpadWorkPointer[6] & 2) ? 0x80 : 0;
  prim->b0 = 0;
  prim->g0 = (scratchpadWorkPointer[6] & 2) ? 0 : 0x80;
  linkGridPrimitive(*(s32*)(p1 + 0), *(s32*)(p1 + 4), 0, 0x18);
}
