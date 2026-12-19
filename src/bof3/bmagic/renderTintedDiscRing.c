#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work as the other lifts of this overlay declare it. The body
 * reads the cell once and takes unsigned byte 9 as the tint scale and unsigned
 * byte 0x29 as the primitive-list index of both link calls. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad cells of the two rings. 0x1F800000 holds the inner radius - the
 * signed halfword of the third argument - and 0x1F800004 the outer radius, one
 * and a half times it. The setup writes the inner radius through its own
 * pointer to 0x1F800000 and the outer one through an absolute `lui $at` store,
 * the first loop reaches both radii and the colour lanes as word offsets of a
 * saved pointer to 0x1F800000, and the second loop takes 0x1F800004 as its base
 * and reaches the inner radius and the colour lanes through the pointer one
 * word below it. */
extern s32 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern s32 scratchpadAngleState; /* @source 0x1F800004 @kind data */

/* Scratchpad colour words: 0x1F80000C takes four times work byte 9 and the
 * three words at 0x1F800010, 0x1F800014 and 0x1F800018 take the three channels
 * of the entry that the fourth argument selects, each times work byte 9. The
 * setup writes them through absolute `lui $at` stores and the two loops re-read
 * the three channels as word offsets of the 0x1F800000 pointer. */
extern s32 scratchpadCentreYState; /* @source 0x1F80000C @kind data */
extern s32 turnDeltaPointerState; /* @source 0x1F800010 @kind data */
extern s32 scratchpadVectors; /* @source 0x1F800014 @kind data */
extern s32 scratchpadEdgeZState; /* @source 0x1F800018 @kind data */

/* Colour table at 0x801F038C inside this overlay image: three byte lanes per
 * entry, addressed through one shared scaled index of the third argument, the
 * three loads naming the three flat symbols of the run. */
extern u8 D_801F038C[]; /* @source 0x801F038C @kind data */
extern u8 D_801F038D[]; /* @source 0x801F038D @kind data */
extern u8 D_801F038E[]; /* @source 0x801F038E @kind data */

/* Shared rotator pair at 0x801782FC and 0x801783C8: the sine and cosine samples
 * of a 12-bit turn in the fixed-point scale the `>> 12` products below divide
 * out. Both are called with the phase argument only, the first with the step
 * phase and the second with the phase of the next step. */
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 */

/* Shared three-vertex primitive seed helper at 0x8017A97C, called on the fresh
 * cursor primitive of every fan pass before the semi-transparency arm, the
 * position the exact draw-group siblings of the bmagic overlays give their own
 * seed helper. */
extern void seedTrianglePrimitive(void *primitive); /* @source 0x8017A97C */

/* Shared graphic-type query feeding the draw-mode texture-page selection: 0x125
 * when it reports 1 or 2 and 0x55 otherwise, the same pair the exact sibling
 * renderFullscreenVerticesMirrored selects. */
s32 GetGraphType(void);

/* @source 0x801EF7D4
 * @behavior Two-ring translucent drawer reached by the four jal sites of the
 *           overlay step at 0x801EF31C, each passing a centre pair, a radius
 *           and a colour ordinal, and by no pointer word in the payload. It
 *           sign-extends the third argument into the scratchpad inner radius
 *           0x1F800000 and writes that radius plus half of it into the outer
 *           radius 0x1F800004, publishes four times work byte 9 into
 *           0x1F80000C, and publishes the three byte lanes of the colour table
 *           entry the fourth argument selects - each times work byte 9 - into
 *           0x1F800010, 0x1F800014 and 0x1F800018. It opens by picking the
 *           draw-mode texture page from GetGraphType - 0x125 when the query
 *           answers 1, 0x125 again when the second call answers 2 and 0x55
 *           otherwise - arms SetDrawMode at g_PrimCursor with dfe 0, dtd 1 and
 *           that word, and appends the 0xC-byte draw-mode packet at the work
 *           object's byte 0x29.
 *           The first pass runs thirty-two steps of an eighth of a turn: each
 *           takes the cursor primitive, seeds it through 0x8017A97C, marks it
 *           semi-transparent, puts the centre pair in vertex 0, the inner-radius
 *           sample of the step phase in vertex 1 and the inner-radius sample of
 *           the next phase in vertex 2 of a POLY_G3, paints all three vertices
 *           with the three colour lanes, and links the 0x1C-byte packet at the
 *           work object's byte 0x29.
 *           The second pass runs thirty-two steps of the same phase stride over
 *           a POLY_G4 seeded with SetPolyG4: vertex 0 and vertex 1 take the
 *           outer-radius samples of the step and next phases, vertex 2 and
 *           vertex 3 the inner-radius samples of the same two phases, the two
 *           outer vertices are painted white (one in each channel) and the two
 *           inner vertices take the three colour lanes; the 0x24-byte packet is
 *           linked at the same index. Every radius sample is the rotator pair
 *           product shifted right twelve added to the centre pair, so the two
 *           passes cover the disc of the inner radius and the band between the
 *           inner and outer radii. The 0x40-byte frame keeps $ra at 0x3C, $fp at
 *           0x38, $s7 to $s0 at 0x34 to 0x18 across the calls. The roles of work
 *           byte 0x29 and of the colour-table ordinals are not established here,
 *           so they stay literals.
 *           Representation notes: the phase arguments are written inline in the
 *           rotator calls, which measured 299 of 307 instructions; a `phase`
 *           and `phase2` local measured 294 of 307 because the compiler hoisted
 *           the mask and shift above the primitive-seed calls. Reusing one
 *           pointer variable for the inner radius and for the colour lanes
 *           measured 278 of 307 because the second loop then reloaded the base
 *           instead of keeping the outer-radius pointer plus the word below it;
 *           a separate `inner` pointer for the setup store and `tint` = outer - 1
 *           for the second loop's colour lanes measured 305 of 307 and 1228 of
 *           1228 bytes, which is this candidate.
 * @status partial
 * @match 99.35
 * @residual Two of 307 instructions differ and every other word, frame, literal,
 *           callee and branch target agrees: the pair `lui $a1,0x1f80` /
 *           `lw $a1,68($a1)` that reads the scratchpad work pointer at the head
 *           of the body is scheduled after `sra $v0,$v0,0x1` and `sw $v1,0($a2)`
 *           here, where the original issues it before them. The load's four
 *           uses, its register and the surrounding stores agree, and moving the
 *           source read of that cell ahead of the inner-radius store, ahead of
 *           the outer-radius expression, or into a direct `g_battle_work[9]`
 *           subscript all measured the same 305 of 307, so the placement is an
 *           instruction-scheduling tie rather than a shape difference.
 */
void renderTintedDiscRing(s32 x, s32 y, s32 radius, s32 colorIndex) {
  POLY_G3 *prim;
  POLY_G4 *quad;
  u8 *work;
  s32 *cells;
  s32 *inner;
  s32 *outer;
  s32 *tint;
  s16 rad;
  s32 index;
  u8 i;
  s32 tpage;

  if (GetGraphType() == 1) {
    tpage = 0x125;
  } else if (GetGraphType() == 2) {
    tpage = 0x125;
  } else {
    tpage = 0x55;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, tpage, 0);
  GpuAppendPrim(g_battle_work[0x29], 0xC);

  rad = radius;
  inner = &scratchpadTypeFlagsTable;
  *inner = rad;
  scratchpadAngleState = rad + rad / 2;
  work = g_battle_work;
  scratchpadCentreYState = work[9] << 2;
  index = (colorIndex & 0xFF) * 3;
  turnDeltaPointerState = D_801F038C[index] * work[9];
  scratchpadVectors = D_801F038D[index] * work[9];
  scratchpadEdgeZState = D_801F038E[index] * work[9];

  cells = &scratchpadTypeFlagsTable;
  i = 0;
  for (; i < 0x20; i++) {
    prim = (POLY_G3 *)g_PrimCursor;
    seedTrianglePrimitive(prim);
    SetSemiTrans(prim, 1);
    prim->x0 = x;
    prim->y0 = y;
    prim->x1 = x + ((mathSineFixed(i << 7) * *cells) >> 12);
    prim->y1 = y + ((mathCosineFixed(i << 7) * *cells) >> 12);
    prim->x2 = x + ((mathSineFixed((i + 1) << 7) * *cells) >> 12);
    prim->y2 = y + ((mathCosineFixed((i + 1) << 7) * *cells) >> 12);
    prim->r0 = cells[4];
    prim->g0 = cells[5];
    prim->b0 = cells[6];
    prim->r1 = cells[4];
    prim->g1 = cells[5];
    prim->b1 = cells[6];
    prim->r2 = cells[4];
    prim->g2 = cells[5];
    prim->b2 = cells[6];
    GpuAppendPrim(g_battle_work[0x29], 0x1C);
  }

  i = 0;
  outer = &scratchpadAngleState;
  tint = outer - 1;
  for (; i < 0x20; i++) {
    quad = (POLY_G4 *)g_PrimCursor;
    SetPolyG4(quad);
    SetSemiTrans(quad, 1);
    quad->x0 = x + ((mathSineFixed(i << 7) * *outer) >> 12);
    quad->y0 = y + ((mathCosineFixed(i << 7) * *outer) >> 12);
    quad->x1 = x + ((mathSineFixed((i + 1) << 7) * *outer) >> 12);
    quad->y1 = y + ((mathCosineFixed((i + 1) << 7) * *outer) >> 12);
    quad->x2 = x + ((mathSineFixed(i << 7) * outer[-1]) >> 12);
    quad->y2 = y + ((mathCosineFixed(i << 7) * outer[-1]) >> 12);
    quad->x3 = x + ((mathSineFixed((i + 1) << 7) * outer[-1]) >> 12);
    quad->y3 = y + ((mathCosineFixed((i + 1) << 7) * outer[-1]) >> 12);
    quad->r0 = 1;
    quad->g0 = 1;
    quad->b0 = 1;
    quad->r1 = 1;
    quad->g1 = 1;
    quad->b1 = 1;
    quad->r2 = tint[4];
    quad->g2 = tint[5];
    quad->b2 = tint[6];
    quad->r3 = tint[4];
    quad->g3 = tint[5];
    quad->b3 = tint[6];
    GpuAppendPrim(g_battle_work[0x29], 0x24);
  }
}
