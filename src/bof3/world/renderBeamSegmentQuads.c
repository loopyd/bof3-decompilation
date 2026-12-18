#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Shared resident vector helper at 0x80178818: it transforms the three-word
 * fixed-point vector handed as arg0 and writes the same triple to arg1, which
 * is why this body hands it the same local vector twice. */
void func_80178818(void* arg0, void* arg1);

/* @source 0x801F311C
 * @behavior Overlay beam segment drawer of the depth-jittered span caller at
 *   0x801F2F30, which passes the four signed halfword screen coordinates of its
 *   last emitted segment: the first pair is one end point and the second pair
 *   the other. It builds the three-word vector (y0 - y1, x1 - x0, 0), the
 *   quarter-turn of the segment direction, hands that vector to the shared
 *   resident vector helper func_80178818 in place, and scales both of its
 *   components by five and down by twelve bits, which is the half-width
 *   offset of the segment. It then fills the first translucent gouraud quad of
 *   0x24 bytes in the shared primitive cursor with SetPolyG4 and SetSemiTrans:
 *   vertices 0 and 2 are the two passed screen points with their grey 0x40
 *   colour triple, and vertices 1 and 3 are the same points moved by the
 *   offset vector with a black triple, so the quad spans one side of the
 *   segment. The quad is linked through the shared append helper with slot 1.
 *   The cursor is then re-read and the previous 0x24-byte quad is copied into
 *   the fresh cursor slot, which keeps the grey base vertices and both colour
 *   triples; vertices 1 and 3 are then moved by the negated offset vector, so
 *   the second quad spans the other side of the segment, and that quad is
 *   linked the same way. Takes four arguments, returns nothing, and reads no
 *   state besides the primitive cursor.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderBeamSegmentQuads(
    s16 arg0, s16 arg1, s16 arg2, s16 arg3) {
  VECTOR delta;
  POLY_G4* prim;

  delta.vx = arg1 - arg3;
  delta.vy = arg2 - arg0;
  delta.vz = 0;
  func_80178818(&delta, &delta);
  delta.vx = (delta.vx * 5) >> 12;
  delta.vy = (delta.vy * 5) >> 12;
  prim = (POLY_G4*)g_PrimCursor;
  SetPolyG4(prim);
  SetSemiTrans(prim, 1);
  prim->x0 = arg0;
  prim->y0 = arg1;
  prim->x1 = arg0 + delta.vx;
  prim->y1 = arg1 + delta.vy;
  prim->x2 = arg2;
  prim->y2 = arg3;
  prim->x3 = arg2 + delta.vx;
  prim->y3 = arg3 + delta.vy;
  prim->r0 = 0x40;
  prim->g0 = 0x40;
  prim->b0 = 0x40;
  prim->r1 = 0;
  prim->g1 = 0;
  prim->b1 = 0;
  prim->r2 = 0x40;
  prim->g2 = 0x40;
  prim->b2 = 0x40;
  prim->r3 = 0;
  prim->g3 = 0;
  prim->b3 = 0;
  GpuAppendPrim(1, 0x24);
  prim = (POLY_G4*)g_PrimCursor;
  prim[0] = prim[-1];
  prim->x1 = arg0 - delta.vx;
  prim->y1 = arg1 - delta.vy;
  prim->x3 = arg2 - delta.vx;
  prim->y3 = arg3 - delta.vy;
  GpuAppendPrim(1, 0x24);
}
