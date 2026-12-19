#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-object pointer cell, bound at 0x1F800044 by this target's map
 * row g_battle_work. This body reads the cell once, before its first call, for
 * the position halfword at 0x14 and the tint byte 9, so the original
 * materialises a single `lui`/`lw 0x44` pair. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad radius cell at 0x1F800000. The body forms its address once and
 * keeps that pointer live across every sampler call, storing the work word 0x14
 * through it as a halfword and reading it back with a signed load for both
 * sample products; the cell is therefore declared as the unsigned halfword the
 * store writes and viewed as s16 for the products. */
extern u16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */

/* Scratchpad third fan vertex at 0x1F800024. The address is formed once and
 * kept in a saved register, so the three-vector shape handed to RotTransPers3
 * is the 0x10 displacement of this cell and the vectors at 0x1F80001C and
 * 0x1F800024 are its 0x8 and 0x10 offsets. */
extern u16 D_1F800024; /* @source 0x1F800024 @kind data */

/* Shared main-executable primitive prologue helper and the two rotation
 * samplers of the same family, all already bound by this target's generated
 * undefined_funcs_auto.txt. The samplers take a 12-bit angle and return the
 * fixed-point sample the `>> 12` products below divide by. */
void seedTrianglePrimitive(void *primitive); /* @source 0x8017A97C */
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 */

/* Shared graphic-type query that selects the draw-mode texture page. */
s32 GetGraphType(void); /* @source 0x8017B2B4 */

/* @source 0x801EF87C
 * @behavior Overlay drawing routine of this payload with no pointer word naming
 *           it: no word of either handler-pointer run addresses this span, so it
 *           is reached only by the call sites of the same overlay. It picks the
 *           draw-mode texture page from GetGraphType: 0x125 when the graph type
 *           is 1 or 2, otherwise 0x55, seeds SetDrawMode on g_PrimCursor with
 *           that page and reserves a 0xC-byte primitive through GpuAppendPrim,
 *           then seeds the scratchpad: the halfword at 0x1F800000 receives the
 *           work word 0x14, the halfword at 0x1F80000A receives work byte 9
 *           shifted left two, the halfword at 0x1F800024 receives the sine
 *           sample of angle 0 scaled by the signed cell at 0x1F800000, the
 *           halfword at 0x1F800026 its cosine twin, and 0x1F800028, 0x1F800020
 *           and 0x1F800018 are cleared. The loop then draws 64 Gouraud triangles
 *           (`i` from 1 while below 0x41): it takes the primitive cursor, calls
 *           seedTrianglePrimitive and SetSemiTrans on it, clears the first shape vector,
 *           copies the third vectors two components into the second, samples
 *           both rotations at phase `i << 6` scaled by the signed radius into
 *           the third vector, and projects the three vectors with RotTransPers3
 *           into the primitive's vertex slots. All nine colour bytes are the
 *           unsigned halfword at 0x1F80000A (offset 0xA of the scratchpad base)
 *           taken with a fresh load per store, then the body reserves the
 *           triangle with GpuAppendPrim(5, 0x1C). Takes no arguments, returns
 *           nothing, and the 0x40-byte frame keeps $ra and $s4..$s0. The
 *           structure, the sampler/projection order and the scratchpad cell
 *           roles follow the exact sibling renderTrianglePulsingRadius, which
 *           shares the draw-mode page choice, the 0xC and 0x1C reservations and
 *           the same guarded triangle loop.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderFanTriangleRing(void) {
  u16 *cells;
  u16 *next;
  u16 *tint;
  POLY_G3 *primitive;
  SVECTOR *shape;
  long depth;
  long flag;
  s32 tpage;
  s32 phase;
  s32 i;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0x125;
  } else {
    tpage = 0x55;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, tpage, 0);
  GpuAppendPrim(5, 0xC);

  cells = &scratchpadTypeFlagsTable;
  next = &D_1F800024;
  *cells = *(s32 *)(g_battle_work + 0x14);
  SPAD_REF(u16, 0xA) = g_battle_work[9] << 2;
  *next = (mathSineFixed(0) * *(s16 *)cells) >> 12;
  SPAD_REF(u16, 0x26) = (mathCosineFixed(0) * *(s16 *)cells) >> 12;
  i = 1;
  shape = (SVECTOR *)(next - 8);
  tint = cells;
  shape[2].vz = 0;
  shape[1].vz = 0;
  shape[0].vz = 0;
  do {
    primitive = (POLY_G3 *)g_PrimCursor;
    seedTrianglePrimitive(primitive);
    SetSemiTrans(primitive, 1);

    shape[0].vx = 0;
    shape[0].vy = 0;
    shape[1].vx = shape[2].vx;
    shape[1].vy = shape[2].vy;

    phase = i << 6;
    shape[2].vx = (mathSineFixed(phase) * *(s16 *)tint) >> 12;
    shape[2].vy = (mathCosineFixed(phase) * *(s16 *)tint) >> 12;
    RotTransPers3(shape, shape + 1, shape + 2, (long *)&primitive->x0,
                  (long *)&primitive->x1, (long *)&primitive->x2, &depth,
                  &flag);

    i++;
    primitive->r0 = tint[5];
    primitive->g0 = tint[5];
    primitive->b0 = tint[5];
    primitive->r1 = tint[5];
    primitive->g1 = tint[5];
    primitive->b1 = tint[5];
    primitive->r2 = tint[5];
    primitive->g2 = tint[5];
    primitive->b2 = tint[5];
    GpuAppendPrim(5, 0x1C);
  } while (i < 0x41);
}
