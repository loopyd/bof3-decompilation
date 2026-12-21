#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* Scratchpad work-object pointer cell at 0x1F800044, the name this overlay's
 * exact lifts use for it. The body reads the cell once and takes three fields
 * of the record through that one pointer: byte 0xB twice, for the leading edge
 * radius and its double, and byte 0xA once for the flat tint scale. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad quad cells. The original materialises the leading-edge base
 * 0x1F800000 into a saved register and reaches its byte-doubled radius cell
 * 0x1F800002 as +2 of it, so both are one pointer below. The four vertex
 * halfwords 0x1F80001C, 0x1F80002C and the tint halfword 0x1F80000A keep their
 * own absolute stores, and the four cleared z halfwords 0x1F800018,
 * 0x1F800020, 0x1F800028 and 0x1F800030 are written through absolute
 * addresses only. */
extern s16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern s16 scratchpadParamState; /* @source 0x1F800002 @kind data */
extern u16 scratchpadCentreXState; /* @source 0x1F80000A @kind data */
extern s16 scratchpadEdgeZState; /* @source 0x1F800018 @kind data */
extern s16 D_1F80001C; /* @source 0x1F80001C @kind data */
extern s16 scratchpadMidYState; /* @source 0x1F80001E @kind data */
extern s16 D_1F800020; /* @source 0x1F800020 @kind data */
extern s16 D_1F800028; /* @source 0x1F800028 @kind data */
extern s16 scratchpadFarXState; /* @source 0x1F80002C @kind data */
extern s16 scratchpadFarYState; /* @source 0x1F80002E @kind data */
extern s16 D_1F800030; /* @source 0x1F800030 @kind data */

/* Shared rotator pair at 0x801782FC and 0x801783C8: the sine and cosine
 * samples of a 12-bit turn in the fixed-point scale the `>> 12` products below
 * divide out. Both are called with the angle argument only, seeded with zero in
 * the entry block and with the pass phase shifted left six in the loop. */
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC @kind function */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 @kind function */

/* @source 0x801EFA30
 * @behavior Draw sixty-four translucent Gouraud quads that together span the
 *           ring between work byte 0xB and twice that radius.
 *           Its only in-image reference is the jal at 0x801EF144 inside the
 *           handler at 0x801EF0A8, taken while the work object's byte 0 is odd
 *           and its byte 2 holds a value below four, between renderScaledQuadRing and
 *           PopMatrix. The body reads no incoming register, so it takes no
 *           arguments and returns nothing.
 *           It picks the draw-mode texture page, 0x125 when GetGraphType
 *           returns 1 or 2 and 0x55 otherwise, calling the query once per test
 *           with no cached answer, arms SetDrawMode on the primitive cursor
 *           g_PrimCursor with dfe 0, dtd 1 and a null RECT, and links the
 *           0xC-byte packet at output slot 5.
 *           It then reads the scratchpad work object once: the unsigned byte
 *           0xB becomes the 0x1F800000 radius and its double the 0x1F800002
 *           radius, and the unsigned byte 0xA times four becomes the tint
 *           halfword 0x1F80000A. The quad is primed at turn zero: the second
 *           vertex takes the rotator samples times the doubled radius shifted
 *           right twelve, the fourth vertex the same samples times the single
 *           radius, and the four z halfwords are cleared.
 *           Each of the sixty-four passes then takes the cursor primitive,
 *           seeds it through SetPolyG4, marks it semi-transparent, moves the
 *           primed doubled-radius edge into the first vertex and the primed
 *           single-radius edge into the third, rebuilds the second and fourth
 *           from four more rotator samples at the step shifted left six (one
 *           sixty-fourth of a turn), and projects the quad through
 *           RotTransPers4 with the primitive vertex pairs at 0x08, 0x10, 0x18
 *           and 0x20 as its screen outputs and two frame words as the depth and
 *           flag results. The two doubled-radius vertices take the constant 1
 *           in every channel and the two single-radius vertices take the tint
 *           in all three, so each translucent band grades from white at the
 *           outer edge to the tint grey at the inner edge. Each pass closes
 *           with one 0x24-byte POLY_G4 packet linked through GpuAppendPrim at
 *           the same output slot. The last pass ends on the prime turn again,
 *           so its far edges land on the primed leading edges and the
 *           sixty-four quads close the full ring.
 *           The 0x50-byte frame keeps $ra, all six $s registers, the six
 *           outgoing stack words of RotTransPers4 and its two results, and the
 *           body writes nothing outside the scratchpad and the primitive it
 *           emits. The roles of work-object byte 0xA beyond the tint scale and
 *           of byte 0xB beyond the two radii are not established, so they stay
 *           offset-anchored and the scratchpad cells are named by address.
 *           The shape comes from the exact sibling
 *           drawTranslucentGouraudQuadRingBetweenWorkByteBAndTwiceWorkByteB
 *           InSixtyFourStepsTintingInnerEdgeByWorkByte5dTimesFour
 *           BmagicMagic22003_801EFC40, whose 0x320-byte span differs from this
 *           one in the single word at 0x801EFAD0 alone: the tint scale there
 *           reads the signed work byte 0x5D, this span reads the unsigned work
 *           byte 0xA, and every other word is equal. This span also has a
 *           byte-identical twin that is still an assembly row,
 *           func_801EFA64 in bmagic/magic226/03, so no lifted source was
 *           available to clone.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderTintRingQuads(
    void) {
  POLY_G4 *prim;
  SVECTOR *shape;
  SVECTOR *mid;
  s16 *near;
  s16 *far;
  u16 *tint;
  s32 phase;
  s32 step;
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

  near = &scratchpadTypeFlagsTable;
  *near = g_battle_work[0xB];
  scratchpadParamState = g_battle_work[0xB] << 1;
  scratchpadCentreXState = g_battle_work[0xA] << 2;

  mid = (SVECTOR *)&D_1F80001C;
  mid->vx = (mathSineFixed(0) * scratchpadParamState) >> 12;
  scratchpadMidYState = (mathCosineFixed(0) * scratchpadParamState) >> 12;
  scratchpadFarXState = (mathSineFixed(0) * *near) >> 12;
  scratchpadFarYState = (mathCosineFixed(0) * *near) >> 12;

  step = 1;
  shape = mid - 1;
  far = near + 1;
  tint = (u16 *)near;
  D_1F800030 = 0;
  D_1F800028 = 0;
  D_1F800020 = 0;
  scratchpadEdgeZState = 0;

  for (; step < 0x41; step++) {
    prim = (POLY_G4 *)g_PrimCursor;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);
    phase = step << 6;
    shape[0].vx = shape[1].vx;
    shape[0].vy = shape[1].vy;
    shape[1].vx = (mathSineFixed(phase) * far[0]) >> 12;
    shape[1].vy = (mathCosineFixed(phase) * far[0]) >> 12;
    shape[2].vx = shape[3].vx;
    shape[2].vy = shape[3].vy;
    shape[3].vx = (mathSineFixed(phase) * far[-1]) >> 12;
    shape[3].vy = (mathCosineFixed(phase) * far[-1]) >> 12;
    RotTransPers4(shape, shape + 1, shape + 2, shape + 3, (long *)&prim->x0,
                  (long *)&prim->x1, (long *)&prim->x2, (long *)&prim->x3,
                  &depth, &flag);
    prim->r0 = 1;
    prim->g0 = 1;
    prim->b0 = 1;
    prim->r1 = 1;
    prim->g1 = 1;
    prim->b1 = 1;
    prim->r2 = tint[5];
    prim->g2 = tint[5];
    prim->b2 = tint[5];
    prim->r3 = tint[5];
    prim->g3 = tint[5];
    prim->b3 = tint[5];
    GpuAppendPrim(5, 0x24);
  }
}
