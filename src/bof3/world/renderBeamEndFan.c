#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Shared rotator pair at 0x801782FC and 0x801783C8: the sine and cosine samples
 * of a 12-bit turn in the fixed-point scale the `>> 12` products below divide
 * out. The first sample feeds the vertex y offset and the second the vertex x
 * offset, which is the same assignment the exact sibling renderTintedDiscRing
 * keeps for its ring of wedges. */
s32 mathSineFixed(s32 angle); /* @source 0x801782FC */
s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 */

/* Shared three-vertex primitive seed helper at 0x8017A97C, called on the fresh
 * cursor primitive of every wedge before the semi-transparency arm. */
void seedTrianglePrimitive(void* primitive); /* @source 0x8017A97C */

/* @source 0x801F34C8
 * @behavior Emits the eight translucent gouraud wedges of one rotated end cap
 *           around the screen halfword point handed in the first two arguments.
 *           Each of the eight steps takes the primitive cursor, seeds it
 *           through seedTrianglePrimitive and turns semi-transparency on, then writes
 *           the three vertices of a POLY_G3: the centre pair itself, and the
 *           point the passed extent (third argument, signed halfword) reaches
 *           along the cosine and sine of the current 12-bit phase, then the
 *           same pair one 0x100 phase step further. The first vertex is the
 *           fixed colour pair 0x80/0x80/0, the other two are black, and the
 *           0x1C-byte triangle is linked through appendRenderPrim with slot 1.
 *           The phase advances by 0x100 per wedge and is read through a 16-bit
 *           local, so the two samples of a step are the masked phase and that
 *           phase plus 0x100, and eight steps sweep half of the 12-bit turn.
 *           The caller renderBeamRotatedBody at 0x801F332C passes each
 *           projected end point with its own converted extent and the heading
 *           offset by a quarter turn, so the two fan passes it makes are the
 *           rotated end quads of the beam. Takes no arguments beyond those
 *           four, calls four shared services and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderBeamEndFan(s16 arg0, s16 arg1, s16 arg2, u16 arg3) {
  POLY_G3* prim;
  u8 i;
  u16 phase;

  phase = arg3;
  for (i = 0; i < 8; i++) {
    prim = (POLY_G3*)g_PrimCursor;
    seedTrianglePrimitive(prim);
    SetSemiTrans(prim, 1);
    prim->x0 = arg0;
    prim->y0 = arg1;
    prim->x1 = arg0 + ((arg2 * mathCosineFixed(phase)) >> 12);
    prim->y1 = arg1 + ((arg2 * mathSineFixed(phase)) >> 12);
    phase += 0x100;
    prim->x2 = arg0 + ((arg2 * mathCosineFixed(phase)) >> 12);
    prim->y2 = arg1 + ((arg2 * mathSineFixed(phase)) >> 12);
    prim->r0 = 0x80;
    prim->g0 = 0x80;
    prim->b0 = 0;
    prim->r1 = 0;
    prim->g1 = 0;
    prim->b1 = 0;
    prim->r2 = 0;
    prim->g2 = 0;
    prim->b2 = 0;
    appendRenderPrim(1, 0x1C);
  }
}
