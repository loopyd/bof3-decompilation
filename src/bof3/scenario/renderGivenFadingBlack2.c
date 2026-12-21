#include "bof3/bof3.h"
#include "gpu/prim.h"

void seedTrianglePrimitive(void* arg0); /* @source 0x8017A97C */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* @source 0x801F8F90
 * @behavior Eight-iteration translucent Gouraud fan emitter. Each iteration
 * re-reads the primitive published at g_PrimCursor, stamps it through
 * seedTrianglePrimitive, marks it semi-transparent through SetSemiTrans with one, and
 * writes the caller center pair into the first vertex at +0x08 and +0x0A. The
 * second vertex pair at +0x10 and +0x12 is that center offset by the
 * radius-scaled samples of the running phase: x takes mathCosineFixed and y takes
 * mathSineFixed, each product with the signed halfword scale shifted right 12,
 * and the third pair at +0x18 and +0x1A repeats it with the phase advanced by
 * 0x100. The first vertex carries the tint byte in all three channels and both
 * arc vertices carry black. The packet is appended through GpuAppendPrim
 * with allocation class 1 and size class 0x1C. It takes the center pointer, a
 * signed scale, a signed phase that it advances in place and an unsigned tint
 * byte, returns nothing, and keeps a 0x30-byte frame for $ra and $s0-$s6.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderGivenFadingBlack(u16* center, s32 scale, s32 phase, u8 tint) {
  POLY_G3* prim;
  s16 radius;
  u16 angle;
  u8 i;

  radius = scale;
  i = 0;
  do {
    prim = (POLY_G3*)g_PrimCursor;
    seedTrianglePrimitive(prim);
    SetSemiTrans(prim, 1);
    angle = phase;
    prim->x0 = center[0];
    prim->y0 = center[1];
    prim->x1 = center[0] + ((radius * mathCosineFixed(angle)) >> 12);
    prim->y1 = center[1] + ((radius * mathSineFixed(angle)) >> 12);
    phase += 0x100;
    angle = phase;
    prim->x2 = center[0] + ((radius * mathCosineFixed(angle)) >> 12);
    prim->y2 = center[1] + ((radius * mathSineFixed(angle)) >> 12);
    prim->r0 = prim->g0 = prim->b0 = tint;
    prim->r2 = prim->g2 = prim->b2 = 0;
    prim->r1 = prim->g1 = prim->b1 = 0;
    GpuAppendPrim(1, 0x1C);
    i++;
  } while (i < 8);
}
