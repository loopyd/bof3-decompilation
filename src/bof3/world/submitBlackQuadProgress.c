#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Shared scenario progress byte the world overlays branch on. */
extern u8 g_ScenarioProgress; /* @source 0x80146864 */

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes. */
extern void stateClearWorkHead(void); /* @source 0x80196070 @kind function */

/* @source 0x801F2D18
 * @behavior Overlay clear-screen submitter: it opens the shared primitive
 *           cursor g_PrimCursor as a semi-transparent POLY_G4 draw pass through
 *           SetDrawMode with dfe 0, dtd 1 and the texture page
 *           GetTPage(2, 2, 0x140, 0x140), appends the 0xC-byte draw-mode packet
 *           under ordering slot 6 through GpuAppendPrim(6, 0xC), stamps the
 *           0x24-byte quad with SetPolyG4, clears all four vertex colours and
 *           spans (0, 0) to (0x140, 0x140), marks it with SetSemiTrans and
 *           appends it under ordering slot 2 through GpuAppendPrim(2, 0x24).
 *           It then reads the shared scenario progress byte 0x80146864 and,
 *           when it reads 1, calls the shared work-state reset helper
 *           0x80196070. Takes no arguments and returns nothing; its 0x20-byte
 *           frame keeps $ra at 0x1C and $s0 at 0x18 across the calls.
 *
 *           Evidence from the original bytes at 0x801F2D18: addiu $sp,$sp,
 *           -0x20 with the constant argument loads for GetTPage(2,2,0x140,
 *           0x140) and sw $ra,0x1C/$s0,0x18, andi $a3,$v0,0xFFFF into
 *           SetDrawMode with sw $zero,0x10 on the stack argument slot,
 *           GpuAppendPrim(6,0xC), the g_PrimCursor load and SetPolyG4, the
 *           twelve zero byte stores to the quad vertices, the 0x140 halfword
 *           stores to x1/x2/y2/x3/y3, SetSemiTrans at 1, GpuAppendPrim(2,0x24),
 *           then lui/lbu of 0x80146864 with addiu $v0,$zero,1, bne and the
 *           jal to 0x80196070.
 *
 *           Shape evidence: the 0xC8-byte drawing body is word-identical to
 *           the map-named sibling submitBlackQuad at 0x801F2C3C, and this span
 *           differs only by appending the progress test and reset call before
 *           the epilogue; the drawing statement order is the one the exact
 *           sibling toggleShadeExpiryShade at 0x801F2F6C records for the same
 *           primitive sequence. The span has no in-payload pointer word and no
 *           in-payload jal, so its role is read from its own bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void submitBlackQuadProgress(void) {
  POLY_G4* quad;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(2, 2, 0x140, 0x140), 0);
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
  if (g_ScenarioProgress == 1) {
    stateClearWorkHead();
  }
}
