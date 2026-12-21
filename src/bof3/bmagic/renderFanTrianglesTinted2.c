#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u16 scratchpadExtentState[]; /* @source 0x1F800006 @kind data */
extern u16 D_1F800024; /* @source 0x1F800024 @kind data */
extern u32 mathSineFixed(s32 phase); /* @source 0x801782FC @kind function */
extern u32 mathCosineFixed(s32 phase); /* @source 0x801783C8 @kind function */
extern void seedTrianglePrimitive(void *primitive); /* @source 0x8017A97C @kind function */
extern s32 GetGraphType(void);

/* @source 0x801EF678
 * @behavior Draws sixteen semi-transparent Gouraud triangle slices in a fan
 *           about the origin from the scratchpad quad frame at 0x1F800014,
 *           using phase steps of 0x100 and the sampler pair at 0x801782FC and
 *           0x801783C8 shifted right five. Selects draw-mode page 0xA5 when
 *           the graph type is 1 or 2 and 0x35 otherwise, links a 0xC-byte
 *           packet at slot 5, then seeds scratchpad halfwords 0x1F800006 with
 *           five times work byte 9 and 0x1F800008, 0x1F80000A and 0x1F80000C
 *           each with three plus a random two-bit count times work byte 9.
 *           The origin vertex takes the halfword at 0x1F800006 in all three
 *           channels and both rim vertices take the halfwords at 0x1F800008,
 *           0x1F80000A and 0x1F80000C; every slice clears the three depth
 *           halfwords, runs the primitive prologue helper at 0x8017A97C and
 *           SetSemiTrans, projects with RotTransPers3 and links a 0x1C-byte
 *           packet at slot 5. The body closes by selecting page 0x25 when the
 *           graph type is 1 or 2 and 0x15 otherwise and linking a 0xC-byte
 *           packet. Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderFanTrianglesTinted(void) {
  u16 *next;
  POLY_G3 *primitive;
  SVECTOR *shape;
  long depth;
  long flag;
  s32 graph;
  s32 phase;
  s32 i;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    graph = 0xA5;
  } else {
    graph = 0x35;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, graph, 0);
  GpuAppendPrim(5, 0xC);

  scratchpadExtentState[0] = g_battle_work[9] * 5;
  SPAD_REF(u16, 0x8u) = ((rand() & 3) + 3) * g_battle_work[9];
  SPAD_REF(u16, 0xAu) = ((rand() & 3) + 3) * g_battle_work[9];
  SPAD_REF(u16, 0xCu) = ((rand() & 3) + 3) * g_battle_work[9];

  next = &D_1F800024;
  *next = mathSineFixed(0) >> 5;
  SPAD_REF(u16, 0x26u) = mathCosineFixed(0) >> 5;

  i = 1;
  shape = (SVECTOR *)(next - 8);
  do {
    phase = i << 8;
    shape[0].vx = 0;
    shape[0].vy = 0;
    shape[1].vx = shape[2].vx;
    shape[1].vy = shape[2].vy;
    shape[2].vx = mathSineFixed(phase) >> 5;
    shape[2].vy = mathCosineFixed(phase) >> 5;
    primitive = (POLY_G3 *)g_PrimCursor;
    shape[2].vz = 0;
    shape[1].vz = 0;
    shape[0].vz = 0;
    seedTrianglePrimitive(primitive);
    SetSemiTrans(primitive, 1);
    RotTransPers3(shape, shape + 1, shape + 2, (long *)&primitive->x0,
                  (long *)&primitive->x1, (long *)&primitive->x2, &depth,
                  &flag);
    primitive->r0 = scratchpadExtentState[0];
    primitive->g0 = scratchpadExtentState[0];
    primitive->b0 = scratchpadExtentState[0];
    primitive->r1 = scratchpadExtentState[1];
    primitive->g1 = scratchpadExtentState[2];
    primitive->b1 = scratchpadExtentState[3];
    primitive->r2 = scratchpadExtentState[1];
    primitive->g2 = scratchpadExtentState[2];
    primitive->b2 = scratchpadExtentState[3];
    GpuAppendPrim(5, 0x1C);
    i++;
  } while (i < 0x11);

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    graph = 0x25;
  } else {
    graph = 0x15;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, graph, 0);
  GpuAppendPrim(5, 0xC);
}
