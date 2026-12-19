#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Shared sampler pair of a 12-bit turn: the sine feeds the x halfwords and the
 * cosine the y halfwords, with unsigned results shifted by this body. */
extern u32 mathSineFixed(s32 phase); /* @source 0x801782FC @kind function */
extern u32 mathCosineFixed(s32 phase); /* @source 0x801783C8 @kind function */

/* Scratchpad tint halfwords at 0x1F800008, 0x1F80000A and 0x1F80000C, seeded
 * by the sibling function at 0x801EF678 before this body runs. The body keeps
 * the address of the first cell in a register and reads the three halfwords as
 * its red, green and blue tint sources. */
extern u16 scratchpadWidthState; /* @source 0x1F800008 @kind data */

/* Scratchpad inner vertex halfword at 0x1F80001C. The body keeps its address
 * in a register and re-bases the quad frame by minus eight bytes; the two
 * remaining seed cells are reached through their own folded addresses. */
extern u16 D_1F80001C; /* @source 0x1F80001C @kind data */

/* @source 0x801EF934
 * @behavior Draws sixteen semi-transparent Gouraud quads around the scratchpad
 *           quad frame at 0x1F800014, using the three tint halfwords 0x1F800008,
 *           0x1F80000A and 0x1F80000C that the sibling function at 0x801EF678
 *           seeds before this body runs. Selects draw-mode page 0xA5 when
 *           GetGraphType returns 1 or 2 and 0x35 otherwise, links a 0xC-byte
 *           packet at slot 5, then seeds the inner edge 0x1F80001C and
 *           0x1F80001E from the sine and cosine samplers at phase zero shifted
 *           right five and the outer edge 0x1F80002C and 0x1F80002E from the
 *           same samples shifted right four. Each of the sixteen passes moves
 *           the previous inner pair into vertex 0 and the previous outer pair
 *           into vertex 2, reseeds vertex 1 from the samplers at the pass phase
 *           shifted right five and vertex 3 from the same samples shifted right
 *           four, clears the four depth halfwords from the last vertex back,
 *           stamps SetPolyG4 and SetSemiTrans, projects the four vertices with
 *           RotTransPers4 into the cursor primitive four corner pairs, tints
 *           vertices 0 and 1 from the three halfword cells and vertices 2 and
 *           3 from one, then links a 0x24-byte packet at slot 5. The body
 *           closes by selecting page 0x25 when the graph type is 1 or 2 and
 *           0x15 otherwise and linking a 0xC-byte packet. Takes no arguments,
 *           returns nothing and keeps a 0x48-byte frame.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderGradedQuadRing(void) {
  u16 *inner;
  SVECTOR *ring;
  u16 *tint;
  POLY_G4 *prim;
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

  i = 1;
  inner = &D_1F80001C;
  ring = (SVECTOR *)(inner - 4);
  tint = &scratchpadWidthState;
  *inner = mathSineFixed(0) >> 5;
  SPAD_REF(u16, 0x1Eu) = mathCosineFixed(0) >> 5;
  SPAD_REF(u16, 0x2Cu) = mathSineFixed(0) >> 4;
  SPAD_REF(u16, 0x2Eu) = mathCosineFixed(0) >> 4;

  do {
    phase = i << 8;
    ring[0].vx = ring[1].vx;
    ring[0].vy = ring[1].vy;
    ring[2].vx = ring[3].vx;
    ring[2].vy = ring[3].vy;
    ring[1].vx = mathSineFixed(phase) >> 5;
    ring[1].vy = mathCosineFixed(phase) >> 5;
    ring[3].vx = mathSineFixed(phase) >> 4;
    ring[3].vy = mathCosineFixed(phase) >> 4;
    prim = (POLY_G4 *)g_PrimCursor;
    ring[3].vz = 0;
    ring[2].vz = 0;
    ring[1].vz = 0;
    ring[0].vz = 0;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);
    RotTransPers4(ring, ring + 1, ring + 2, ring + 3, (long *)&prim->x0,
                  (long *)&prim->x1, (long *)&prim->x2, (long *)&prim->x3,
                  &depth, &flag);
    prim->r0 = tint[0];
    prim->g0 = tint[1];
    prim->b0 = tint[2];
    prim->r1 = tint[0];
    prim->g1 = tint[1];
    prim->b1 = tint[2];
    prim->r2 = 1;
    prim->g2 = 1;
    prim->b2 = 1;
    prim->r3 = 1;
    prim->g3 = 1;
    prim->b3 = 1;
    GpuAppendPrim(5, 0x24);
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
