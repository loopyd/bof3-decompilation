#include "bof3/bof3.h"
#include "gpu/prim.h"

/* @source 0x801F2E10
 * @behavior Overlay clear-screen submitter: it opens the shared primitive
 *           cursor g_PrimCursor as a semi-transparent POLY_G4 draw pass through
 *           SetDrawMode with dfe 0, dtd 1 and the texture page
 *           GetTPage(2, 0, 0x140, 0x140), appends the 0xC-byte draw-mode packet
 *           under ordering slot 6 through GpuAppendPrim(6, 0xC), stamps the
 *           0x24-byte quad with SetPolyG4, clears all four vertex colours and
 *           spans (0, 0) to (0x140, 0x140), marks it with SetSemiTrans and
 *           appends it under ordering slot 2 through GpuAppendPrim(2, 0x24).
 *           Takes no arguments and returns nothing; its 0x20-byte frame keeps
 *           $ra at 0x1C and $s0 at 0x18 across the calls.
 *
 *           Evidence from the original bytes at 0x801F2E10: addiu $sp,$sp,
 *           -0x20 with addiu $a0,$zero,2, addu $a1,$zero,$zero, addiu
 *           $a2/$a3,$zero,0x140 for GetTPage(2,0,0x140,0x140), sw $ra,0x1C and
 *           $s0,0x18, andi $a3,$v0,0xFFFF into SetDrawMode with sw $zero,0x10,
 *           GpuAppendPrim(6,0xC), SetPolyG4, the twelve zero vertex byte stores,
 *           the four 0x140 halfword stores, SetSemiTrans at 1 and
 *           GpuAppendPrim(2,0x24), followed by the 0x20-byte epilogue.
 *
 *           Shape and naming evidence: this 0xDC-byte body is word-identical to
 *           the map-named sibling submitBlackQuad at 0x801F2C3C apart from the
 *           second GetTPage argument (0 here against 2 there), and that
 *           parameter difference also changes the emitted addiu into addu, so
 *           the two spans are not same-shape for an ordinal licence. The
 *           payload holds no pointer word equal to 0x801F2E10 and no jal
 *           reaches it, so no separate semantic role is evidenced and the
 *           unknown role keeps the raw placeholder as naming debt.
 * @status exact
 * @match 100.00
 * @residual none
 */
void submitOpaqueBlackQuad(void) {
  POLY_G4* quad;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(2, 0, 0x140, 0x140), 0);
  GpuAppendPrim(6, 0xC);
  quad = (POLY_G4*)g_PrimCursor;
  SetPolyG4(quad);
  quad->r0 = quad->r1 = 0;
  quad->g0 = quad->g1 = 0;
  quad->b0 = quad->b1 = 0;
  quad->r2 = quad->r3 = 0;
  quad->g2 = quad->g3 = 0;
  quad->b2 = quad->b3 = 0;
  quad->x0 = 0;
  quad->y0 = 0;
  quad->x1 = 0x140;
  quad->y1 = 0;
  quad->x2 = 0;
  quad->y2 = 0x140;
  quad->x3 = 0x140;
  quad->y3 = 0x140;
  SetSemiTrans((POLY_G4*)g_PrimCursor, 1);
  GpuAppendPrim(2, 0x24);
}
