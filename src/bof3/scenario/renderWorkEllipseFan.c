#include "bof3/bof3.h"

extern u8* g_PrimCursor; /* @source 0x8014598C @kind bss */
extern void appendRenderPrim(u8 arg0, u8 arg1); /* @source 0x8014E5A0 @kind function */
extern void renderRotatedEllipseFan(VECTOR* point, s16 width, s16 height, u16 angle, u8 shade0, u8 shade1); /* @source 0x801D1FF8 @kind function */

/* @source 0x801D230C
 * @behavior Per-frame fan renderer of the scratchpad work object published at
 * pointer cell 0x1F800044. It first arms the draw mode for texture page
 * 0x380/0x100 at g_PrimCursor, queues the 0x0C-byte draw-mode packet at
 * 0x8014E5A0 with slot 1, then copies the work object position words at
 * 0x34, 0x38 and 0x3C into a local VECTOR and calls the rotated ellipse fan
 * emitter at 0x801D1FF8 with that point, the signed extent halfwords at 0x2E
 * and 0x30, the unsigned angle halfword at 0x32 and shade bytes 0xC0 and 0.
 * It takes no arguments, returns nothing and its 0x30-byte frame holds the
 * local point at $sp+0x18, the outgoing draw-mode argument at $sp+0x10 and
 * $ra at $sp+0x28.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderWorkEllipseFan(void) {
  u8* work;
  u16 tpage;
  VECTOR point;

  tpage = GetTPage(0, 1, 0x380, 0x100);
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, tpage, 0);
  appendRenderPrim(1, 0xC);
  work = SPAD_PTR_SLOT(u8, 0x44u);
  point.vx = *(s32*)(work + 0x34);
  point.vy = *(s32*)(work + 0x38);
  point.vz = *(s32*)(work + 0x3C);
  renderRotatedEllipseFan(&point, *(s16*)(work + 0x2E),
      *(s16*)(work + 0x30), *(u16*)(work + 0x32), 0xC0, 0);
}
