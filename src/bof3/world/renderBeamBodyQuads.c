#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Shared rotator pair at 0x801783C8 and 0x801782FC: the cosine and sine
 * samples of a 12-bit turn in the fixed-point scale the >> 12 products below
 * divide out. The first of the pair feeds the vertex x offset and the second
 * the vertex y offset, the assignment the exact sibling renderBeamRotatedBody
 * of this overlay and the beam quad emitter of world04 area168 keep. */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */

/* @source 0x801F3618
 * @behavior Overlay beam body drawer: it emits the two translucent gouraud
 *   quads of 0x24 bytes that span the segment between the two projected screen
 *   pairs handed as arg0/arg1 and arg4/arg5, each end carrying its own signed
 *   halfword extent (arg2, arg6) and unsigned halfword phase (arg3, arg7).
 *   The shared primitive cursor is read once, seeded through SetPolyG4 and
 *   SetSemiTrans, and the first quad takes the two passed pairs as its base
 *   vertices 0 and 1 with the grey 0x80/0x80/0 colour triple, and as vertices
 *   2 and 3 the first pair moved along the sine and cosine of its own phase
 *   scaled by its extent and the second pair moved along that of its phase
 *   offset by 0x800, both with a black triple. That quad is linked through the
 *   shared append helper with slot 1, the cursor is advanced one 0x24-byte
 *   size class and the quad is copied into the new slot, so the second quad
 *   keeps both base vertices and both colour triples. Vertices 2 and 3 of the
 *   copy are then rebuilt with the two phases swapped, the first end at its
 *   phase offset by 0x800 and the second at its own phase, and the copy is
 *   linked the same way, so the two quads close the body around the segment.
 *   Takes eight arguments, returns nothing and reads no state besides the
 *   primitive cursor.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderBeamBodyQuads(
    s16 arg0, s16 arg1, s16 arg2, u16 arg3, s16 arg4, s16 arg5, s16 arg6,
    u16 arg7) {
  POLY_G4* prim;

  prim = (POLY_G4*)g_PrimCursor;
  SetPolyG4(prim);
  SetSemiTrans(prim, 1);
  prim->x0 = arg0;
  prim->y0 = arg1;
  prim->x1 = arg4;
  prim->y1 = arg5;
  prim->x2 = arg0 + ((arg2 * mathCosineFixed(arg3)) >> 12);
  prim->y2 = arg1 + ((arg2 * mathSineFixed(arg3)) >> 12);
  prim->x3 = arg4 + ((arg6 * mathCosineFixed(arg7 + 0x800)) >> 12);
  prim->y3 = arg5 + ((arg6 * mathSineFixed(arg7 + 0x800)) >> 12);
  prim->r0 = 0x80;
  prim->g0 = 0x80;
  prim->b0 = 0;
  prim->r1 = 0x80;
  prim->g1 = 0x80;
  prim->b1 = 0;
  prim->r2 = 0;
  prim->g2 = 0;
  prim->b2 = 0;
  prim->r3 = 0;
  prim->g3 = 0;
  prim->b3 = 0;
  GpuAppendPrim(1, 0x24);
  prim++;
  *prim = prim[-1];
  prim->x2 = arg0 + ((arg2 * mathCosineFixed(arg3 + 0x800)) >> 12);
  prim->y2 = arg1 + ((arg2 * mathSineFixed(arg3 + 0x800)) >> 12);
  prim->x3 = arg4 + ((arg6 * mathCosineFixed(arg7)) >> 12);
  prim->y3 = arg5 + ((arg6 * mathSineFixed(arg7)) >> 12);
  GpuAppendPrim(1, 0x24);
}
