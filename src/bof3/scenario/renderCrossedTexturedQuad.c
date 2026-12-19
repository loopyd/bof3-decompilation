#include "bof3/bof3.h"
#include "gpu/prim.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
extern u8 D_801FE5E8[]; /* @source 0x801FE5E8 @kind data */

void func_801AFF04(const void* arg0, void* arg1);
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3);

/* @source 0x801F9500
 * @behavior Draws one semi-transparent textured quad from the two three-word
 * vectors passed in $a0 and $a1. It selects the UV table at D_801FE5E8 (or that
 * table plus six when bit 2 of work byte 6 is set), seeds the primitive at
 * g_PrimCursor through SetPolyFT4, marks it semi-transparent, then projects the
 * first vertex pair from a mixed sign combination of the two vectors chosen by
 * bit 0 of work byte 6, the second from their sum, the third from their
 * difference and the fourth from the opposite mixed combination. It writes the
 * four texture coordinate pairs from the table bytes at offset 4 and 5 adding
 * 0x18 to the horizontal and 0x10 to the vertical members on the later
 * vertices, takes its texture page from GetTPage(1, 1, table halfword 0, table
 * halfword 2), its CLUT from GetClut(0xA0, 0x1F0), sets the colour bytes to
 * 0x20 and links the primitive through linkGridPrimitive with the first vector
 * words, kind 0 and the 0x28-byte POLY_FT4 size. It takes the two input
 * vectors, returns nothing and its 0x48-byte frame keeps $ra and $s0-$s3 across
 * the calls plus a 0x10-byte unused local region.
 *
 * Evidence: the two pointer arguments are the work pointers 0x34 and 0x0C
 * handed by the lifted handlers advanceWorkTripleRender (0x801F8BC4) and
 * subtractWorkTripleRender (0x801F8F4C); the vertex projection shape mirrors
 * the exact sibling renderCrossedProjectedQuad (0x801F92F0) including the z
 * assignment duplicated in both branch arms to keep the join-block load-delay
 * nops, and the POLY_FT4 offsets match the libgpu layout.
 * Levers: the data lever is ineligible because the span opens on its own
 * prologue, closes on jr $ra and holds no data blob; the carve lever is
 * ineligible because 0x801F9500 is one declared row ending at the next
 * declared entry 0x801F97CC; the clone lever is ineligible because no
 * byte-identical twin exists.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderCrossedTexturedQuad(u8* arg0, u8* arg1) {
  VECTOR point;
  u16 unused[8];
  POLY_FT4* prim;
  u8* table;

  table = D_801FE5E8;
  if (scratchpadWorkPointer[6] & 4) {
    table += 6;
  }
  prim = (POLY_FT4*)g_PrimCursor;
  SetPolyFT4(prim);
  SetSemiTrans(prim, 1);
  if (!(scratchpadWorkPointer[6] & 1)) {
    point.vx = *(s32*)(arg0 + 0) - *(s32*)(arg1 + 0);
    point.vy = *(s32*)(arg0 + 4) + *(s32*)(arg1 + 4);
    point.vz = *(s32*)(arg0 + 8) + *(s32*)(arg1 + 8);
  } else {
    point.vx = *(s32*)(arg0 + 0) + *(s32*)(arg1 + 0);
    point.vy = *(s32*)(arg0 + 4) - *(s32*)(arg1 + 4);
    point.vz = *(s32*)(arg0 + 8) + *(s32*)(arg1 + 8);
  }
  func_801AFF04(&point, &prim->x0);
  point.vx = *(s32*)(arg0 + 0) + *(s32*)(arg1 + 0);
  point.vy = *(s32*)(arg0 + 4) + *(s32*)(arg1 + 4);
  point.vz = *(s32*)(arg0 + 8) + *(s32*)(arg1 + 8);
  func_801AFF04(&point, &prim->x1);
  point.vx = *(s32*)(arg0 + 0) - *(s32*)(arg1 + 0);
  point.vy = *(s32*)(arg0 + 4) - *(s32*)(arg1 + 4);
  point.vz = *(s32*)(arg0 + 8) - *(s32*)(arg1 + 8);
  func_801AFF04(&point, &prim->x2);
  if (!(scratchpadWorkPointer[6] & 1)) {
    point.vx = *(s32*)(arg0 + 0) + *(s32*)(arg1 + 0);
    point.vy = *(s32*)(arg0 + 4) - *(s32*)(arg1 + 4);
    point.vz = *(s32*)(arg0 + 8) - *(s32*)(arg1 + 8);
  } else {
    point.vx = *(s32*)(arg0 + 0) - *(s32*)(arg1 + 0);
    point.vy = *(s32*)(arg0 + 4) + *(s32*)(arg1 + 4);
    point.vz = *(s32*)(arg0 + 8) - *(s32*)(arg1 + 8);
  }
  func_801AFF04(&point, &prim->x3);
  prim->u0 = table[4];
  prim->v0 = table[5];
  prim->u1 = table[4] + 0x18;
  prim->v1 = table[5];
  prim->u2 = table[4];
  prim->v2 = table[5] + 0x10;
  prim->u3 = table[4] + 0x18;
  prim->v3 = table[5] + 0x10;
  prim->tpage = GetTPage(1, 1, *(s16*)(table + 0), *(s16*)(table + 2));
  prim->clut = GetClut(0xA0, 0x1F0);
  prim->r0 = 0x20;
  prim->g0 = 0x20;
  prim->b0 = 0x20;
  linkGridPrimitive(*(s32*)(arg0 + 0), *(s32*)(arg0 + 4), 0, 0x28);
}
