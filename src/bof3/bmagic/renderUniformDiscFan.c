#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-object pointer cell at 0x1F800044, the name this overlay's
 * exact lifts use for it. The body reads the cell once and takes two fields of
 * the record through that one pointer: unsigned byte 0xB as the disc radius and
 * signed byte 0x5D as the tint source. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad cells. The original materialises the radius cell 0x1F800000 into a
 * saved register, seeds and primes the fan through it, and then keeps one copy
 * of that address for the whole loop, reaching the radius as the signed
 * halfword at +0 and the tint halfword 0x1F80000A as its +5 halfword, so both
 * are one pointer below and the priming pointer dies before the loop so its
 * register is free for the primitive. The corner pair at 0x1F800024 keeps its
 * own symbol for the two primed stores, the cells 0x1F800018, 0x1F800020 and
 * 0x1F800028 are written through absolute addresses only, and the three corners
 * live at 0x1F800014, 0x1F80001C and 0x1F800024 as a second pointer below. */
extern s16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern u16 scratchpadCentreXState; /* @source 0x1F80000A @kind data */
extern s16 scratchpadEdgeZState; /* @source 0x1F800018 @kind data */
extern s16 D_1F800020; /* @source 0x1F800020 @kind data */
extern u16 D_1F800024; /* @source 0x1F800024 @kind data */
extern s16 scratchpadBandYState; /* @source 0x1F800026 @kind data */
extern s16 D_1F800028; /* @source 0x1F800028 @kind data */

/* Shared rotator pair at 0x801782FC and 0x801783C8: the sine and cosine samples
 * of a 12-bit turn in the fixed-point scale the `>> 12` products below divide
 * out. Both are called with the phase argument only, seeded with zero in the
 * entry block and with the pass phase shifted left six in the loop. */
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 */

/* Shared three-vertex primitive seed helper at 0x8017A97C, called on the fresh
 * cursor primitive of every pass before the semi-transparency arm, the position
 * the exact draw-group siblings of this target give their own seed helper. No
 * symbol in the main executable names that address, so it keeps its raw name. */
extern void seedTrianglePrimitive(void *arg0); /* @source 0x8017A97C */

/* @source 0x801EF9F0
 * @behavior Draw helper of this overlay's work-byte-2 handler group. Its only
 *           in-image reference is the jal at 0x801EF040 inside the handler at
 *           0x801EEFBC, taken beside the call to renderTintingInnerEdge, so it
 *           takes no arguments and returns nothing.
 *           It picks the draw-mode texture page, 0x125 when GetGraphType returns
 *           1 or 2 and 0x55 otherwise, calling the query once per test with no
 *           cached answer, arms SetDrawMode on the primitive cursor g_PrimCursor
 *           with dfe 0, dtd 1 and a null RECT, and links the 0xC-byte packet at
 *           output slot 5.
 *           It then reads the scratchpad work object once: the unsigned byte 0xB
 *           becomes the 0x1F800000 radius and the signed byte 0x5D times four
 *           becomes the tint halfword 0x1F80000A. The fan is primed at turn
 *           zero, where the second corner pair 0x1F800024 and 0x1F800026 takes
 *           the rotator samples times that radius shifted right twelve, and the
 *           three cleared corner depths 0x1F800018, 0x1F800020 and 0x1F800028
 *           are written last.
 *           Each of the sixty-four passes then takes the cursor primitive,
 *           seeds it through seedTrianglePrimitive, marks it semi-transparent, shifts the
 *           pass index left six (one sixty-fourth of a turn) as the phase, clears
 *           the origin corner pair at 0x1F800014 and 0x1F800016, carries the
 *           previous far corner 0x1F800024 and 0x1F800026 into the middle corner
 *           0x1F80001C and 0x1F80001E, and rebuilds that far corner from four
 *           more rotator samples times the radius shifted right twelve. It
 *           projects the three corners through RotTransPers3 into the primitive
 *           vertex pairs at 0x08, 0x10 and 0x18 and writes the one tint halfword
 *           into the red, green and blue bytes of all three vertices of the
 *           0x1C-byte POLY_G3, so every vertex carries the same colour and the
 *           whole disc renders one uniform tint. It closes with one 0x1C-byte
 *           packet linked at output slot 5. The three corner pairs span a whole
 *           turn in sixty-four equal wedges, so the passes fill the full disc.
 *           The 0x40-byte frame keeps $ra at 0x3C, $s4 at 0x38, $s3 at 0x34, $s2
 *           at 0x30, $s1 at 0x2C and $s0 at 0x28 plus the fifth SetDrawMode
 *           argument at 0x10, which the same slot doubles as the first of the
 *           four RotTransPers3 stack arguments at 0x10 to 0x1C and the sampler
 *           outputs at 0x20 and 0x24. The tint halfword is re-read as a fresh
 *           unsigned load before each of the nine channel stores because the byte
 *           stores to the primitive may alias it. The body writes nothing outside
 *           the scratchpad and the primitive it emits.
 *           The roles of work-object byte 0x5D beyond the tint scale and of byte
 *           0xB beyond the radius are not established, so they stay
 *           offset-anchored and the scratchpad cells are named by address. No
 *           payload under out/binaries holds these 592 bytes, so no byte-identical
 *           twin exists; the statement order, the offset-anchored cell views and
 *           the declaration style follow the exact sibling renderTintingInnerEdge
 *           beside it at 0x801EFC40, whose draw-mode head, primed corner and
 *           per-pass cursor seed, semi-transparency arm and slot-5 link this span
 *           shares, and the exact sibling renderGreyDiscFan, which fans the same
 *           0x1F800014/0x1F80001C/0x1F800024 corner triad through RotTransPers3
 *           into a POLY_G3. Every literal, cell, work offset and tint form here
 *           comes from this span's own bytes.
 *           Representation notes: a separate unsigned tint pointer kept beside
 *           the priming radius pointer measured 109 of 148 instructions with an
 *           extra saved register and a 600-byte body, and copying the priming
 *           pointer into a second signed pointer measured 117 of 151 and 604
 *           bytes, because the priming pointer then stayed live through the loop;
 *           one signed loop pointer read as the radius at +0 and cast for the
 *           unsigned tint halfword at +5 measured 148 of 148 instructions and 592
 *           of 592 bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderUniformDiscFan(void) {
  POLY_G3 *prim;
  SVECTOR *shape;
  SVECTOR *mid;
  s16 *near;
  s16 *tint;
  s32 phase;
  s32 step;
  s32 tpage;
  s32 shade;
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
  shade = *(s8 *)(g_battle_work + 0x5D);
  scratchpadCentreXState = shade << 2;

  mid = (SVECTOR *)&D_1F800024;
  mid->vx = (mathSineFixed(0) * *near) >> 12;
  scratchpadBandYState = (mathCosineFixed(0) * *near) >> 12;

  step = 1;
  shape = mid - 2;
  tint = near;
  D_1F800028 = 0;
  D_1F800020 = 0;
  scratchpadEdgeZState = 0;

  for (; step < 0x41; step++) {
    prim = (POLY_G3 *)g_PrimCursor;
    seedTrianglePrimitive(prim);
    SetSemiTrans(prim, 1);
    phase = step << 6;
    shape[1].vx = shape[2].vx;
    shape[1].vy = shape[2].vy;
    shape[0].vx = 0;
    shape[0].vy = 0;
    shape[2].vx = (mathSineFixed(phase) * *tint) >> 12;
    shape[2].vy = (mathCosineFixed(phase) * *tint) >> 12;
    RotTransPers3(shape, shape + 1, shape + 2, (long *)&prim->x0,
                  (long *)&prim->x1, (long *)&prim->x2, &depth, &flag);
    prim->r0 = ((u16 *)tint)[5];
    prim->g0 = ((u16 *)tint)[5];
    prim->b0 = ((u16 *)tint)[5];
    prim->r1 = ((u16 *)tint)[5];
    prim->g1 = ((u16 *)tint)[5];
    prim->b1 = ((u16 *)tint)[5];
    prim->r2 = ((u16 *)tint)[5];
    prim->g2 = ((u16 *)tint)[5];
    prim->b2 = ((u16 *)tint)[5];
    GpuAppendPrim(5, 0x1C);
  }
}
