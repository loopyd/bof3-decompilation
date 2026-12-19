#include "bof3/scenario/scena00_internal.h"

void func_8017A9E0(void* x); /* @source 0x8017A9E0 */

/* @source 0x801F85F0
 * @behavior Rotating two-quad ring emitter. It takes a screen centre in x
 * and y and a signed halfword radius in the low halfword of arg2, and runs
 * sixteen passes over the 0x1000-per-turn phase that starts at 0xFC00 and
 * advances by 0x80 per pass. Each pass re-reads the primitive cursor, stamps
 * it through func_8017A9E0 and clears SetSemiTrans, then emits one textured
 * Gouraud quad on the left of the centre and one on the right. The left quad
 * spans the horizontal chord between the circle point at the pass angle and
 * the vertical centre line: x1 is the centre x, x0 is the centre x minus
 * (radius times cosine of the angle) shifted right by 12, and y0 and y1 are
 * the centre y plus the radius times the sine shifted right by 12; vertex 2
 * and vertex 3 repeat that at the phase advanced by 0x80, with the same
 * texture rows taken from the cosine and sine shifted right by 7 through the
 * 0x20 texel scale. The right quad mirrors it about the centre: x0 and x2 are
 * the centre x, x1 and x3 are the centre x plus the scaled cosine, and its
 * texture columns use the same shifted samples with u0 and u2 cleared. Both
 * quads take GetTPage(2, 0, 0x340, 0x100), SetSemiTrans with zero and
 * appendRenderPrim with allocation class 2 and the 0x34-byte POLY_GT4 size;
 * the left quad is grey-to-blue at the rim and the right quad grey-to-red.
 * Takes three arguments, returns nothing, and its 0x40-byte frame keeps $ra,
 * $fp and $s0-$s7 over the single byte pass counter at 0x10. Its callers,
 * 0x801F774C, 0x801F73D4, 0x801F7320, 0x801F7688 and 0x801F75E4, pass the
 * scratch work object's projected halfwords 0x2E and 0x30 and its halfword
 * 0x32.
 *
 * Name evidence: the shape is the same rotating emitted ring the exact sibling
 * renderRotatingCircleStrips lifts for the fixed-radius case - identical
 * call pair mathCosineFixed/mathSineFixed, identical GetTPage(2, 0, 0x340,
 * 0x100) and appendRenderPrim(2, 0x34), and the same grey/blue and grey/red
 * vertex tints - here driven by the pass angle rather than by a row. The
 * statement order and offset spelling follow the original's own bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRotatingRingQuads(s32 arg0, s32 arg1, s32 arg2) {
  POLY_GT4* prim;
  u16 x;
  s32 y;
  s16 r;
  u16 phase;
  u16 next;
  s32 a;
  s32 b;
  u8 i;
  u16 t;

  x = arg0;
  y = arg1;
  r = (s16)arg2;
  phase = 0xFC00;
  i = 0;
  do {
    prim = (POLY_GT4*)g_PrimCursor;
    func_8017A9E0(prim);
    SetSemiTrans(prim, 0);
    a = phase;
    next = phase + 0x80;
    t = x - ((r * mathCosineFixed(a)) >> 12);
    prim->x1 = x;
    prim->x0 = t;
    b = next;
    t = y + ((r * mathSineFixed(a)) >> 12);
    prim->y1 = t;
    prim->y0 = t;
    t = x - ((r * mathCosineFixed(b)) >> 12);
    prim->x3 = x;
    prim->x2 = t;
    t = y + ((r * mathSineFixed(b)) >> 12);
    prim->y3 = t;
    prim->y2 = t;
    prim->u0 = 0x3F - ((mathCosineFixed(a) * 0x20) >> 12);
    prim->u1 = 0x3F;
    t = ((mathSineFixed(a) * 0x20) >> 12) + 0x40;
    prim->v1 = t;
    prim->v0 = t;
    prim->u2 = 0x3F - ((mathCosineFixed(b) * 0x20) >> 12);
    prim->u3 = 0x3F;
    t = ((mathSineFixed(b) * 0x20) >> 12) + 0x40;
    prim->v3 = t;
    prim->v2 = t;
    prim->r0 = prim->g0 = 0x40;
    prim->b0 = 0x80;
    prim->r1 = prim->g1 = prim->b1 = 0x60;
    prim->r2 = prim->g2 = 0x40;
    prim->b2 = 0x80;
    prim->r3 = prim->g3 = prim->b3 = 0x60;
    prim->tpage = GetTPage(2, 0, 0x340, 0x100);
    appendRenderPrim(2, 0x34);
    prim = (POLY_GT4*)g_PrimCursor;
    func_8017A9E0(prim);
    SetSemiTrans(prim, 0);
    prim->x0 = x;
    prim->x1 = x + ((r * mathCosineFixed(a)) >> 12);
    t = y + ((r * mathSineFixed(a)) >> 12);
    prim->x2 = x;
    prim->y1 = t;
    prim->y0 = t;
    prim->x3 = x + ((r * mathCosineFixed(b)) >> 12);
    t = y + ((r * mathSineFixed(b)) >> 12);
    i++;
    prim->y3 = t;
    prim->y2 = t;
    prim->u0 = 0;
    prim->u1 = (u8)((u32)mathCosineFixed(a) >> 7);
    t = ((mathSineFixed(a) * 0x20) >> 12) - 0x40;
    prim->v1 = t;
    prim->v0 = t;
    prim->u2 = 0;
    prim->u3 = (u8)((u32)mathCosineFixed(b) >> 7);
    t = ((mathSineFixed(b) * 0x20) >> 12) - 0x40;
    prim->v3 = t;
    prim->v2 = t;
    prim->r0 = prim->g0 = prim->b0 = 0x60;
    prim->r1 = 0x80;
    prim->g1 = prim->b1 = 0x40;
    prim->r2 = prim->g2 = prim->b2 = 0x60;
    prim->r3 = 0x80;
    prim->g3 = prim->b3 = 0x40;
    prim->tpage = GetTPage(2, 0, 0x340, 0x100);
    appendRenderPrim(2, 0x34);
    phase = next;
  } while (i < 0x10);
}
