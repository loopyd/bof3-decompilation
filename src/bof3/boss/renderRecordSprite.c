#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-record pointer cell, bound by its own D_ name and not by
 * SPAD_PTR_SLOT: this body materializes the base itself for its single record
 * access group (lui $v1,0x1F80 / lw $v1,68($v1)), while the macro's
 * absolute-constant lvalue makes the compiler hold 0x1F800044 in a callee-saved
 * register and load through offset zero. */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind data */

/* @source 0x800C1C08
 * @behavior Overlay sprite draw helper, called by the two render steps of this
 *   payload's byte-3 handler run: it arms SetDrawMode on g_PrimCursor with
 *   GetTPage(2, 0, 0x340, 0x100), dfe 0, dtd 0 and no texture window, queues the
 *   0xC-byte draw-mode packet on output list 1 through GpuAppendPrim, then fills
 *   the SPRT on g_PrimCursor. The sprite keeps the constant grey 0x80 colour
 *   bytes, takes x0 from the work record word at 0x18 minus 0x28, y0 from the
 *   work record word at 0x1C plus the word at 0x20 minus 0x3C, u0 as zero,
 *   v0 from the halfword argument, w as 0x68 and h as 0x56, runs SetSprt and
 *   queues the 0x14-byte sprite on output list 1. The 0x20-byte frame keeps $ra
 *   and $s0, the latter holding the argument across the calls. The record words
 *   at 0x18 and 0x1C/0x20 feed the sprite x and y coordinates, and the argument
 *   is the texture V coordinate; the function writes no state outside the
 *   primitive cursor and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRecordSprite(u16 arg0) {
  SPRT *sprite;
  u8 *work;
  s32 a;
  s32 b;

  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0, GetTPage(2, 0, 0x340, 0x100), 0);
  GpuAppendPrim(1, 0xC);
  sprite = (SPRT *)g_PrimCursor;
  sprite->r0 = 0x80;
  sprite->g0 = 0x80;
  sprite->b0 = 0x80;
  work = D_1F800044;
  sprite->x0 = *(u32 *)(work + 0x18) - 0x28;
  a = *(s32 *)(work + 0x1C);
  b = *(s32 *)(work + 0x20) - 0x3C;
  sprite->y0 = a + b;
  sprite->w = 0x68;
  sprite->u0 = 0;
  sprite->v0 = arg0;
  sprite->h = 0x56;
  SetSprt(sprite);
  GpuAppendPrim(1, 0x14);
}
