#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-record pointer cell, bound by its own D_ name and not by
 * SPAD_PTR_SLOT: this body materializes the base itself for its single record
 * access group (lui $a0,0x1F80 / lw $a0,68($a0)), while the macro's
 * absolute-constant lvalue makes the compiler hold 0x1F800044 in a callee-saved
 * register and load through offset zero. */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind data */

/* @source 0x800C1CD8
 * @behavior Overlay textured quad draw helper, called by the frame step
 *   renderCounterPairStep at 0x800C1A24: it arms SetDrawMode on g_PrimCursor
 *   with GetTPage(2, 0, 0x340, 0x100), dfe 0, dtd 0 and no texture window,
 *   queues the 0xC-byte draw-mode packet on output list 1 through
 *   GpuAppendPrim, then fills the POLY_FT4 on g_PrimCursor. The quad keeps the
 *   constant grey 0x80 colour bytes, takes its tpage from the same
 *   GetTPage(2, 0, 0x340, 0x100) call, x0 and x2 from the work record word at
 *   0x18 minus 0x28, x1 and x3 from that word plus 0x40, y0 and y1 as zero,
 *   y2 and y3 from the work record word at 0x1C plus the word at 0x20 minus
 *   0x3C, u0 and u2 as zero, u1 and u3 as 0x68, and every v coordinate from the
 *   halfword argument. It runs SetPolyFT4 and queues the 0x28-byte quad on
 *   output list 1. The 0x28-byte frame keeps $ra, $s0 and $s1, with $s0 holding
 *   g_PrimCursor and $s1 the argument across the calls. The function writes no
 *   state outside the primitive cursor and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRecordQuad(u16 arg0) {
  POLY_FT4 *primitive;
  u8 *work;

  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0, GetTPage(2, 0, 0x340, 0x100), 0);
  GpuAppendPrim(1, 0xC);
  primitive = (POLY_FT4 *)g_PrimCursor;
  primitive->tpage = GetTPage(2, 0, 0x340, 0x100);
  primitive->r0 = 0x80;
  primitive->g0 = 0x80;
  primitive->b0 = 0x80;
  work = D_1F800044;
  primitive->x0 = *(u32 *)(work + 0x18) - 0x28;
  primitive->y0 = 0;
  primitive->x1 = *(u32 *)(work + 0x18) + 0x40;
  primitive->y1 = 0;
  primitive->x2 = *(u32 *)(work + 0x18) - 0x28;
  {
    u32 a;
    u32 b;
    a = *(u32 *)(work + 0x1C);
    b = *(u32 *)(work + 0x20) - 0x3C;
    primitive->y2 = a + b;
  }
  primitive->x3 = *(u32 *)(work + 0x18) + 0x40;
  {
    u32 a;
    u32 b;
    a = *(u32 *)(work + 0x1C);
    b = *(u32 *)(work + 0x20) - 0x3C;
    primitive->y3 = a + b;
  }
  primitive->u0 = 0;
  primitive->v0 = arg0;
  primitive->u1 = 0x68;
  primitive->v1 = arg0;
  primitive->u2 = 0;
  primitive->v2 = arg0;
  primitive->u3 = 0x68;
  primitive->v3 = arg0;
  SetPolyFT4(primitive);
  GpuAppendPrim(1, 0x28);
}
