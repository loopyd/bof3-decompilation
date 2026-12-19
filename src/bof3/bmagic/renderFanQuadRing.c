#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-object pointer cell, bound at 0x1F800044 by this target's map
 * row g_battle_work. This body reads the cell once, before its first call, for
 * the position halfword at 0x14 and the tint byte 9, so the original
 * materialises a single `lui`/`lw 0x44` pair. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad radius pair at 0x1F800000 and 0x1F800002. The first is the signed
 * radius the body seeds from work word 0x14 and reads back with signed loads;
 * the second is the doubled radius, seeded as an unsigned halfword through its
 * own absolute address and then reached in the loop through the pointer
 * `outer = radius + 1` and its -2 displacement. The first cell is reached
 * through a pointer local for the two pre-loop seeds and the loop copy. */
extern s16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */

/* Doubled scratchpad radius halfword at 0x1F800002, written once with the work
 * word 0x14 shifted left one and read with a signed load for the inner pair of
 * vertex samples. */
extern s16 scratchpadParamState; /* @source 0x1F800002 @kind data */

/* Scratchpad second quad vertex at 0x1F80001C. The address is formed once and
 * kept in a saved register, so the four-vector shape handed to RotTransPers4 is
 * the 0x8 displacement of this cell while the vectors at 0x1F80001C and
 * 0x1F80002C are its 0x0 and 0x10 offsets. */
extern u16 D_1F80001C; /* @source 0x1F80001C @kind data */

/* Shared rotation samplers of the main executable, already bound by this
 * target's generated undefined_funcs_auto.txt: they take a 12-bit angle and
 * return the fixed-point sample the `>> 12` products below divide by. */
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 */

/* Shared graphic-type query that selects the draw-mode texture page. */
s32 GetGraphType(void); /* @source 0x8017B2B4 */

/* @source 0x801EFACC
 * @behavior Overlay drawing routine of this payload with no pointer word naming
 *           it: no word of either handler-pointer run addresses this span, so it
 *           is reached only by the call sites of the same overlay. It picks the
 *           draw-mode texture page from GetGraphType: 0x125 when the graph type
 *           is 1 or 2, otherwise 0x55, then seeds SetDrawMode on g_PrimCursor
 *           with that page and reserves a 0xC-byte primitive through
 *           GpuAppendPrim. It reads the work word 0x14 once into the scratchpad
 *           radius halfword 0x1F800000 and once shifted left one into
 *           0x1F800002, writes work byte 9 shifted left two into the halfword at
 *           0x1F80000A, and seeds the four pre-loop quad vectors: the sine
 *           sample of angle 0 scaled by the doubled radius at 0x1F80001C, its
 *           cosine twin at 0x1F80001E, the sine sample of angle 0 scaled by the
 *           base radius at 0x1F80002C and its cosine twin at 0x1F80002E; the
 *           halfwords at 0x1F800030, 0x1F800028, 0x1F800020 and 0x1F800018 are
 *           cleared. The loop then draws 64 Gouraud quads (`i` from 1 while
 *           below 0x41): it takes the primitive cursor, calls SetPolyG4 and
 *           SetSemiTrans on it, copies the second vector into the first and the
 *           fourth into the third, samples both rotations at phase `i << 6`
 *           scaled by the doubled radius into the second vector and by the base
 *           radius into the fourth, and projects the four vectors with
 *           RotTransPers4 into the primitive's vertex slots. Colour bytes 0..1
 *           are the constant 1, and the colour bytes 2 and 3 are the unsigned
 *           halfword at offset 0xA of the scratchpad base taken with a fresh
 *           load per store, after which the body reserves the quad with
 *           GpuAppendPrim(5, 0x24). Takes no arguments, returns nothing, and the
 *           0x50-byte frame keeps $ra and $s6..$s0. The structure, the
 *           pointer-local radii, the sampler/projection order and the colour
 *           order follow the exact sibling renderGouraudQuadRing, which shares
 *           the same body with its own page constants, phase shift, loop bound
 *           and per-channel colour cells.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderFanQuadRing(void) {
  POLY_G4 *prim;
  SVECTOR *shape;
  SVECTOR *mid;
  u8 *work;
  s16 *radius;
  s16 *outer;
  s16 *cells;
  s32 i;
  s32 phase;
  s32 tpage;
  long depth;
  long flag;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0x125;
  } else {
    tpage = 0x55;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, tpage, 0);
  GpuAppendPrim(5, 0xC);

  work = g_battle_work;
  radius = &scratchpadTypeFlagsTable;
  *radius = *(s32 *)(work + 0x14);
  scratchpadParamState = *(s32 *)(work + 0x14) << 1;
  SPAD_REF(u16, 0x0Au) = work[9] << 2;

  mid = (SVECTOR *)&D_1F80001C;
  mid->vx = (mathSineFixed(0) * scratchpadParamState) >> 12;
  SPAD_REF(s16, 0x1Eu) = (mathCosineFixed(0) * scratchpadParamState) >> 12;
  SPAD_REF(s16, 0x2Cu) = (mathSineFixed(0) * *radius) >> 12;
  SPAD_REF(s16, 0x2Eu) = (mathCosineFixed(0) * *radius) >> 12;

  i = 1;
  shape = mid - 1;
  outer = radius + 1;
  cells = radius;
  SPAD_REF(s16, 0x30u) = 0;
  SPAD_REF(s16, 0x28u) = 0;
  SPAD_REF(s16, 0x20u) = 0;
  SPAD_REF(s16, 0x18u) = 0;

  for (; i < 0x41; i++) {
    prim = (POLY_G4 *)g_PrimCursor;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);
    phase = i << 6;
    shape[0].vx = shape[1].vx;
    shape[0].vy = shape[1].vy;
    shape[1].vx = (mathSineFixed(phase) * outer[0]) >> 12;
    shape[1].vy = (mathCosineFixed(phase) * outer[0]) >> 12;
    shape[2].vx = shape[3].vx;
    shape[2].vy = shape[3].vy;
    shape[3].vx = (mathSineFixed(phase) * outer[-1]) >> 12;
    shape[3].vy = (mathCosineFixed(phase) * outer[-1]) >> 12;
    RotTransPers4(shape, shape + 1, shape + 2, shape + 3, (long *)&prim->x0,
                  (long *)&prim->x1, (long *)&prim->x2, (long *)&prim->x3,
                  &depth, &flag);
    prim->r0 = 1;
    prim->g0 = 1;
    prim->b0 = 1;
    prim->r1 = 1;
    prim->g1 = 1;
    prim->b1 = 1;
    prim->r2 = *(u16 *)(cells + 5);
    prim->g2 = *(u16 *)(cells + 5);
    prim->b2 = *(u16 *)(cells + 5);
    prim->r3 = *(u16 *)(cells + 5);
    prim->g3 = *(u16 *)(cells + 5);
    prim->b3 = *(u16 *)(cells + 5);
    GpuAppendPrim(5, 0x24);
  }
}
