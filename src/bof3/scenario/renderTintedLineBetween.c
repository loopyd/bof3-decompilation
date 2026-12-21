#include "bof3/bof3.h"

extern u8* g_PrimCursor; /* @source 0x8014598C @kind bss */

void appendRenderPrim(u8 arg0, u8 arg1); /* @source 0x8014E5A0 */
void func_8017AA80(void* arg0);
void func_801AFE18(void* arg0);
void func_801AFF04(const void* arg0, void* arg1);

/* @source 0x801F7E34
 * @behavior Overlay drawing helper called from the per-frame work handler
 * stateAngleLineAdvance (0x801F7C24) with the work object's point at +0x34,
 * the point at +0x0C and the tint byte 0x40: it arms the draw mode with
 * GetTPage(0, 1, 0x3C0, 0) installed on the packet at g_PrimCursor through
 * SetDrawMode with dfe 0 and dtd 1 and queues the 0xC-byte DR_MODE under OT
 * slot 1 through appendRenderPrim. It then initialises the 0x20-byte projection
 * scratch through func_801AFE18, stamps the 0x10-byte LINE_F2 at g_PrimCursor
 * through func_8017AA80 (SetLineF2) and marks it semi-transparent, projects
 * the first point through func_801AFF04 into the local screen pair and copies
 * its x and y halfwords into the primitive corners +0x08 and +0x0A, projects
 * the second point into the same pair and copies its x and y halfwords into
 * +0x0C and +0x0E, writes the tint argument into the red and green channels
 * +0x04 and +0x05 with blue +0x06 zero, and queues the finished 0x10-byte
 * packet under OT slot 1. It takes the two three-word points and the tint
 * byte and returns nothing; no jal and no pointer word in the payload targets
 * 0x801F7E34, whose only reference is the jal inside stateAngleLineAdvance
 * (0x801F7C24), so the arguments are structural.
 *
 * Evidence: the 0x10 packet size, the SetSemiTrans(1) call, the four corner
 * halfword stores and the three colour byte stores fix the packet as a
 * LINE_F2; the draw-mode arming sequence has the same shape as the sibling
 * renderGouraudFanTriangles (0x801F8C04 of emi/scenario/scena03/00), which
 * matched exact when this seed was written, and the resident stampers
 * func_8017AA80/func_801AFF04 match the sibling lifts
 * renderCrossedProjectedLines (0x801F9020) and renderSegmentCoreFans
 * (0x801D1370), both exact when this seed was written. Levers: the data lever is ineligible because the span opens
 * on its own prologue, ends on jr $ra and holds no data blob; the carve lever
 * is ineligible because 0x801F7E34 is one declared row ending at the next
 * declared entry 0x801F7F28; the clone lever is declined because a full
 * payload scan of all 398 out/binaries files finds no byte-identical copy of
 * the 0xF4-byte span.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderTintedLineBetween(const void* arg0, const void* arg1, u8 arg2) {
  LINE_F2* prim;
  u16 sxy[4];
  u8 scratch[0x20];

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(0, 1, 0x3C0, 0), 0);
  appendRenderPrim(1, 0xC);
  func_801AFE18(scratch);
  prim = (LINE_F2*)g_PrimCursor;
  func_8017AA80(prim);
  SetSemiTrans(prim, 1);
  func_801AFF04(arg0, sxy);
  prim->x0 = sxy[0];
  prim->y0 = sxy[1];
  func_801AFF04(arg1, sxy);
  prim->x1 = sxy[0];
  prim->y1 = sxy[1];
  prim->r0 = arg2;
  prim->g0 = arg2;
  prim->b0 = 0;
  appendRenderPrim(1, 0x10);
}
