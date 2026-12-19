#include "bof3/bof3.h"
#include "gpu/prim.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

void func_801AFF04(const void* arg0, void* arg1);
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8017AA80(void* arg0);

/* @source 0x801F9020
 * @behavior Draws a four-point flat line and a two-point flat line from the
 * two three-word vectors passed in $a0 and $a1. It projects the sum of the two
 * vectors into the first screen pair, then uses bit 0 of work byte 6 to choose
 * between mixed sign combinations of the two vectors for the second and third
 * projected pairs, and projects the difference into the fourth pair. It seeds
 * the primitive at g_PrimCursor through SetLineF4, marks it non
 * semi-transparent, fills its four screen pairs from the projected pairs in the
 * order first, second, fourth and third, sets its colour bytes to 0xFF and
 * links it through linkGridPrimitive with the first vector words and size 0x1C. It
 * then seeds the second primitive at g_PrimCursor through func_8017AA80, marks
 * it non semi-transparent, fills its two screen pairs from the first and third
 * projected pairs, sets its colour bytes to 0xFF and links it through
 * linkGridPrimitive with the first vector words and size 0x10. It takes the two
 * input vectors, returns nothing and its 0x60-byte frame keeps $ra and $s0-$s2
 * across the calls plus the 0x20-byte projection scratch region.
 *
 * Evidence: the two pointer arguments are the work pointers 0x34 and 0x0C
 * handed by the lifted handlers advanceWorkTripleRender (0x801F8BC4) and
 * subtractWorkTripleRender (0x801F8F4C); func_801AFF04 projects a VECTOR to a
 * screen pair as the exact sibling renderLineQuadsBetween (0x801F4798) shows,
 * func_8017AA80 sits at the SetLineF2 slot between SetTile and SetLineF4, and
 * the two link calls match the shared linkGridPrimitive size protocol. The
 * unused 0x20-byte local region reproduces the original 0x60-byte frame.
 * Levers: the data lever is ineligible because the span opens on its own
 * prologue, closes on jr $ra and holds no data blob; the carve lever is
 * ineligible because 0x801F9020 is one declared row ending at the next
 * declared entry 0x801F92F0; the clone lever is ineligible because no
 * byte-identical twin exists.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderCrossedProjectedLines(u8* arg0, u8* arg1) {
  VECTOR point;
  u16 screen[8];
  u8 scratch[0x20];
  LINE_F4* prim4;
  LINE_F2* prim2;

  point.vx = *(s32*)(arg0 + 0) + *(s32*)(arg1 + 0);
  point.vy = *(s32*)(arg0 + 4) + *(s32*)(arg1 + 4);
  point.vz = *(s32*)(arg0 + 8) + *(s32*)(arg1 + 8);
  func_801AFF04(&point, &screen[0]);
  if (!(scratchpadWorkPointer[6] & 1)) {
    point.vx = *(s32*)(arg0 + 0) - *(s32*)(arg1 + 0);
    point.vy = *(s32*)(arg0 + 4) + *(s32*)(arg1 + 4);
    point.vz = *(s32*)(arg0 + 8) + *(s32*)(arg1 + 8);
  } else {
    point.vx = *(s32*)(arg0 + 0) + *(s32*)(arg1 + 0);
    point.vy = *(s32*)(arg0 + 4) - *(s32*)(arg1 + 4);
    point.vz = *(s32*)(arg0 + 8) + *(s32*)(arg1 + 8);
  }
  func_801AFF04(&point, &screen[2]);
  if (!(scratchpadWorkPointer[6] & 1)) {
    point.vx = *(s32*)(arg0 + 0) + *(s32*)(arg1 + 0);
    point.vy = *(s32*)(arg0 + 4) - *(s32*)(arg1 + 4);
    point.vz = *(s32*)(arg0 + 8) - *(s32*)(arg1 + 8);
  } else {
    point.vx = *(s32*)(arg0 + 0) - *(s32*)(arg1 + 0);
    point.vy = *(s32*)(arg0 + 4) + *(s32*)(arg1 + 4);
    point.vz = *(s32*)(arg0 + 8) - *(s32*)(arg1 + 8);
  }
  func_801AFF04(&point, &screen[4]);
  point.vx = *(s32*)(arg0 + 0) - *(s32*)(arg1 + 0);
  point.vy = *(s32*)(arg0 + 4) - *(s32*)(arg1 + 4);
  point.vz = *(s32*)(arg0 + 8) - *(s32*)(arg1 + 8);
  func_801AFF04(&point, &screen[6]);
  prim4 = (LINE_F4*)g_PrimCursor;
  SetLineF4(prim4);
  SetSemiTrans(prim4, 0);
  prim4->x0 = screen[0];
  prim4->y0 = screen[1];
  prim4->x1 = screen[2];
  prim4->y1 = screen[3];
  prim4->x2 = screen[6];
  prim4->y2 = screen[7];
  prim4->x3 = screen[4];
  prim4->y3 = screen[5];
  prim4->r0 = 0xFF;
  prim4->g0 = 0xFF;
  prim4->b0 = 0xFF;
  linkGridPrimitive(*(s32*)(arg0 + 0), *(s32*)(arg0 + 4), 0, 0x1C);
  prim2 = (LINE_F2*)g_PrimCursor;
  func_8017AA80(prim2);
  SetSemiTrans(prim2, 0);
  prim2->x0 = screen[0];
  prim2->y0 = screen[1];
  prim2->x1 = screen[4];
  prim2->y1 = screen[5];
  prim2->r0 = 0xFF;
  prim2->g0 = 0xFF;
  prim2->b0 = 0xFF;
  linkGridPrimitive(*(s32*)(arg0 + 0), *(s32*)(arg0 + 4), 0, 0x10);
}
