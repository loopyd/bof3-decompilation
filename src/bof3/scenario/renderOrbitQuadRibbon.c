#include "bof3/bof3.h"

extern u8* g_PrimCursor; /* @source 0x8014598C @kind bss */
extern void appendRenderPrim(u8 arg0, u8 arg1); /* @source 0x8014E5A0 @kind function */
extern void func_801AFF04(const void* arg0, void* arg1); /* @source 0x801AFF04 @kind function */
extern s32 mathSineFixed(s32 arg0); /* @source 0x801782FC @kind function */
extern s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 @kind function */

/* @source 0x801D1D20
 * @behavior Gouraud ribbon emitter called by raiseUntilPhase at 0x801D0FC0.
 * It takes two three-word position vectors and two shade bytes. It arms the
 * draw mode for texture page 0x380/0x100 at g_PrimCursor and queues the
 * 0x0C-byte draw-mode packet at 0x8014E5A0 with slot 1, then projects the
 * first and second input positions offset by the 0x801783C8/0x801782FC
 * samples of phase 0xFE00 scaled by 0x140 and shifted right 4 and the 0xFE00
 * phase into two local screen pairs through 0x801AFF04. It then runs sixteen
 * iterations of one semi-transparent POLY_G4 at g_PrimCursor: vertices 0 and 1
 * reuse the two projected pairs, the phase advances by 0x80, the two input
 * positions are re-offset by the samplers of that phase, projected into the
 * same two pairs and stored as vertices 2 and 3, the first and third colour
 * triplets take the first shade byte and the second and fourth take the second
 * shade byte, and the 0x24-byte packet is queued through 0x8014E5A0 with slot
 * 1. It takes the two position pointers and two shade bytes, returns nothing
 * and its 0x80-byte frame holds the two 16-byte local vectors at
 * $sp+0x28/$sp+0x38, the two 8-byte screen pairs at $sp+0x48/$sp+0x50, the
 * outgoing draw-mode argument at $sp+0x10 and saves $ra and $s0-$s7.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderOrbitQuadRibbon(VECTOR* first, VECTOR* second, u8 shade0,
    u8 shade1) {
  POLY_G4* prim;
  u8 frame_reserve[0x10];
  VECTOR point1;
  VECTOR point2;
  u16 screen1[4];
  u16 screen2[4];
  u16 tpage;
  s32 phase;
  u16 angle;
  u8 i;

  tpage = GetTPage(0, 1, 0x380, 0x100);
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, tpage, 0);
  appendRenderPrim(1, 0xC);

  point1.vx = first->vx + ((mathCosineFixed(0xFE00) * 0x140) >> 4);
  point1.vy = first->vy + ((mathSineFixed(0xFE00) * 0x140) >> 4);
  point1.vz = first->vz;
  func_801AFF04(&point1, screen1);
  point2.vx = second->vx + ((mathCosineFixed(0xFE00) * 0x140) >> 4);
  point2.vy = second->vy + ((mathSineFixed(0xFE00) * 0x140) >> 4);
  point2.vz = second->vz;
  func_801AFF04(&point2, screen2);

  phase = 0xFE00;
  i = 0;
  do {
    prim = (POLY_G4*)g_PrimCursor;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);
    prim->x0 = screen1[0];
    prim->y0 = screen1[1];
    prim->x1 = screen2[0];
    prim->y1 = screen2[1];
    phase += 0x80;
    angle = phase;
    point1.vx = first->vx + ((mathCosineFixed(angle) * 0x140) >> 4);
    point1.vy = first->vy + ((mathSineFixed(angle) * 0x140) >> 4);
    point1.vz = first->vz;
    func_801AFF04(&point1, screen1);
    point2.vx = second->vx + ((mathCosineFixed(angle) * 0x140) >> 4);
    point2.vy = second->vy + ((mathSineFixed(angle) * 0x140) >> 4);
    point2.vz = second->vz;
    func_801AFF04(&point2, screen2);
    prim->x2 = screen1[0];
    prim->y2 = screen1[1];
    prim->x3 = screen2[0];
    prim->y3 = screen2[1];
    prim->r0 = shade0;
    prim->g0 = shade0;
    prim->b0 = shade0;
    prim->r1 = shade1;
    prim->g1 = shade1;
    prim->b1 = shade1;
    prim->r2 = shade0;
    prim->g2 = shade0;
    prim->b2 = shade0;
    prim->r3 = shade1;
    prim->g3 = shade1;
    prim->b3 = shade1;
    appendRenderPrim(1, 0x24);
    i++;
  } while (i < 16);
}
