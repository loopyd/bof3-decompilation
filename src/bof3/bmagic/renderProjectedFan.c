#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work as the other exact lifts of this overlay declare it. The
 * body reads the cell once, before the first scratchpad store, and reaches work
 * byte 0xA through that one load. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad scale word at 0x1F800000, bound by the target's generated
 * undefined_syms_auto.txt. The pre-loop publishes sixteen times unsigned work
 * byte 0xA there once and every later sample reads the word back, so the cell
 * stays one named row and the loop reaches it through its own pointer local:
 * the original keeps the pre-loop base and the loop base as two live values,
 * carrying the second as a copy of the first at loop entry. */
extern s32 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */

/* Third of the three consecutive SVECTORs this body projects, at scratchpad
 * 0x1F800024 (the earlier two sit at 0x1F800014 and 0x1F80001C), bound by the
 * target's generated undefined_syms_auto.txt. The pre-loop seeds this vertex,
 * and the loop reaches the whole triplet from it, one vertex back for the
 * middle vertex and two back for the origin vertex. */
extern SVECTOR D_1F800024; /* @source 0x1F800024 @kind data */

/* Shared fixed-point samplers of the main executable, declared per caller as
 * the bmagic fan siblings do; both take a 12-bit phase and return the sample
 * the `>> 12` products below divide by. */
extern s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* Shared primitive seed helper that sits between the cursor read and
 * SetSemiTrans, the position the bmagic fan siblings of other overlays give
 * their own seed helper. */
extern void seedTrianglePrimitive(void *arg0); /* @source 0x8017A97C */

/* Shared graphic-type query feeding the draw-mode texture page argument. */
extern s32 GetGraphType(void); /* @source 0x8017B2B4 */

/* @source 0x801EF71C
 * @behavior Projected fan draw step of this overlay. It picks a draw-mode
 *           texture page, 0x125 while GetGraphType answers 1 or 2 and 0x55
 *           otherwise, calling the query once per test with no cached result,
 *           arms SetDrawMode on the primitive cursor g_PrimCursor with dfe 0,
 *           dtd 1 and a null RECT, and links that 0xC-byte packet under
 *           ordering-table slot 5. It then publishes sixteen times unsigned work
 *           byte 0xA at scratchpad word 0x1F800000 and seeds the last of three
 *           SVECTORs at scratchpad 0x1F800024 from the phase zero samples,
 *           scaled by that word and shifted right by twelve; the three depth
 *           elements of the triplet start cleared. The loop emits sixteen
 *           translucent Gouraud triangles, one per phase step 0x100 through
 *           0x1000: it stamps the cursor as a POLY_G3, marks it semi transparent
 *           with 1, moves the previous rim point into the middle vertex, resets
 *           the origin vertex, samples the next rim point from the phase and
 *           the same scale, and projects the three vertices with RotTransPers3
 *           straight into the packet packed coordinate words at offsets 8, 0x10
 *           and 0x18. Vertex zero carries the grey 0x60 and both rim vertices
 *           carry 1, and each 0x1C-byte packet is linked under slot 5. It reads
 *           no incoming register, so it takes no arguments and returns nothing;
 *           the 0x48-byte frame keeps $s0 to $s6 and $ra, and the scratchpad
 *           triplet stays in $s2 across the sixteen passes. The draw-mode pick,
 *           the packet seed, the projection and the colour stamps follow the
 *           statement order of the exact sibling renderOriginRadiusTimes, which
 *           owns the same cursor, samplers, packet type and RotTransPers3 call;
 *           every literal, phase step, loop bound and radius scale of this span
 *           comes from its own bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderProjectedFan(void) {
  POLY_G3 *prim;
  u8 *work;
  SVECTOR *verts;
  SVECTOR *third;
  s32 *radius;
  s32 *scale;
  s32 graph;
  s32 step;
  u16 x;
  u16 y;
  long p;
  long flag;

  if (GetGraphType() == 1) {
    graph = 0x125;
  } else if (GetGraphType() == 2) {
    graph = 0x125;
  } else {
    graph = 0x55;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, graph, 0);
  GpuAppendPrim(5, 0xC);

  work = g_battle_work;
  radius = &scratchpadTypeFlagsTable;
  *radius = work[0xA] << 4;
  third = &D_1F800024;
  third->vx = (mathSineFixed(0) * *radius) >> 12;
  third->vy = (mathCosineFixed(0) * *radius) >> 12;
  step = 1;
  verts = third - 2;
  scale = radius;
  PSX_REF(u16, 0x1F800028u) = 0;
  PSX_REF(u16, 0x1F800020u) = 0;
  PSX_REF(u16, 0x1F800018u) = 0;
  do {
    prim = (POLY_G3 *)g_PrimCursor;
    seedTrianglePrimitive(prim);
    SetSemiTrans(prim, 1);
    x = verts[2].vx;
    y = verts[2].vy;
    verts[0].vx = 0;
    verts[0].vy = 0;
    verts[1].vx = x;
    verts[1].vy = y;
    verts[2].vx = (mathSineFixed(step << 8) * *scale) >> 12;
    verts[2].vy = (mathCosineFixed(step << 8) * *scale) >> 12;
    RotTransPers3(&verts[0], &verts[1], &verts[2], (long *)&prim->x0,
                  (long *)&prim->x1, (long *)&prim->x2, &p, &flag);
    prim->r0 = 0x60;
    prim->g0 = 0x60;
    prim->b0 = 0x60;
    prim->r1 = 1;
    prim->g1 = 1;
    prim->b1 = 1;
    prim->r2 = 1;
    prim->g2 = 1;
    prim->b2 = 1;
    step++;
    GpuAppendPrim(5, 0x1C);
  } while (step < 0x11);
}
