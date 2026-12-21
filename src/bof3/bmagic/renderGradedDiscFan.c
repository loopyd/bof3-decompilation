#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map as g_battle_work. The original reads it before the loop for the opening
 * angle byte and reloads it after every RotTransPers3 for the tint byte, so the
 * cell is re-read through its own lui/lw pair at each site. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad radius word at 0x1F800000. The original keeps this base in $s4
 * across the whole loop and reaches the tint word at 0x1F80000C as $s4 plus
 * 0xC, so the loop reads and writes both cells through the same pointer. */
extern s32 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */

/* Scratchpad tint word at 0x1F80000C, the grey value the loop publishes and
 * reads back for the first vertex colour bytes. */
extern s32 scratchpadCentreYState; /* @source 0x1F80000C @kind data */

/* Scratchpad phase cell at 0x1F800008, published once before the loop from the
 * work byte 0x09 angle sample and reused as the opening base value. */
extern s32 scratchpadWidthState; /* @source 0x1F800008 @kind data */

/* Scratchpad next-sample cell at 0x1F800024: the original forms this address
 * into $s1 before the loop and later derives the vertex triplet base
 * 0x1F800014 by subtracting 0x10, so the three vertices are addressed through
 * this cell rather than through a symbol at their first halfword. Its y
 * neighbour at 0x1F800026 and z neighbour at 0x1F800028 are published through
 * literal addresses, the absolute lui/addiu form the compiler emits for direct
 * fixed-address stores. */
extern u16 D_1F800024; /* @source 0x1F800024 @kind data */

/* Shared rotator pair at 0x801782FC and 0x801783C8: the samples of a 12-bit
 * turn in the fixed-point scale the >> 12 products below divide out. The
 * opening sample takes work byte 0x09 shifted left six; the per-pass calls take
 * the pass index shifted left eight. */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* Shared primitive seed helper at 0x8017A97C, called on the fresh cursor
 * primitive before it is marked semi-transparent. */
void seedTrianglePrimitive(void *arg0); /* @source 0x8017A97C */

/* Shared graphic-type query feeding the draw-mode texture-page argument. */
s32 GetGraphType(void);

/* @source 0x801F01AC
 * @behavior Translucent Gouraud triangle fan emitter of this overlay draw
 *           group: no jal, pointer word or table entry of this payload names
 *           the span and it reads no incoming register, so the overlay loader
 *           entry is its only route and it takes no arguments.
 *           It first picks the opening draw-mode texture-page argument 0x125
 *           when GetGraphType returns 1 or 2 and 0x55 otherwise, arms SetDrawMode
 *           on g_PrimCursor with dfe 0, dtd 1 and a null RECT, and appends a
 *           0xC-byte packet to output list 5 through appendRenderPrim. It then
 *           publishes the fan numbers: radius word 0x1F800000 is set to 0x180,
 *           the phase cell 0x1F800008 becomes the sine of work byte 0x09 low
 *           six bits shifted left six, scaled by << 9 and >> 12 and biased by
 *           0x400, and the opening base offset is the cosine of that phase
 *           times 0x180 shifted right twelve. The radius word is then set to
 *           0x30 and the triplet tip at 0x1F800024 and 0x1F800026 is seeded
 *           from mathSineFixed(0) and mathCosineFixed(0) times that radius shifted
 *           right twelve, with base offset added to the y halfword and 0x200
 *           stored at 0x1F800028.
 *           The sixteen-pass loop walks the phase by 0x100 each pass, carries
 *           the previous tip from 0x1F800024/0x1F800026 into the second vertex
 *           of the triplet at 0x1F800014, sets the first vertex to (0, base
 *           offset, 0x200), and fills the third vertex with the current sine
 *           and cosine samples times the radius shifted right twelve at z
 *           0x200, so each triangle is a flat wedge from the base to consecutive
 *           points on the 0x30-radius circle.
 *           Each pass takes a fresh g_PrimCursor POLY_G3, seeds it through
 *           seedTrianglePrimitive, marks it semi-transparent, projects the triplet
 *           through RotTransPers3 into the primitive vertex pairs at 0x08, 0x10
 *           and 0x18 with two frame words as depth and flag results, then sets
 *           the first vertex colour bytes to work byte 0x0A times three as a
 *           grey published at scratchpad word 0x1F80000C and the other two
 *           vertices to 1 in every channel, and appends the 0x1C-byte packet to
 *           output list 5. After the loop it reselects the draw mode with
 *           texture-page argument 0x25 when GetGraphType returns 1 or 2 and
 *           0x15 otherwise, and appends a closing 0xC-byte packet to list 5.
 *           The 0x48-byte frame keeps $ra, all six saved registers and the
 *           outgoing RotTransPers3 stack words.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderGradedDiscFan(
    void) {
  POLY_G3 *prim;
  SVECTOR *shape;
  u16 *next;
  s32 *cells;
  s32 *radius;
  s32 base;
  s16 center;
  long depth;
  long flag;
  s32 graph;
  s32 step;
  s32 i;
  s16 vz;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    graph = 0x125;
  } else {
    graph = 0x55;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, graph, 0);
  appendRenderPrim(5, 0xC);

  cells = &scratchpadTypeFlagsTable;
  *cells = 0x180;
  scratchpadWidthState = ((mathSineFixed((g_battle_work[0x09] & 0x3F) << 6) << 9) >> 12) + 0x400;
  do {
    i = 1;
  } while (0);
  base = (mathCosineFixed(scratchpadWidthState) * *cells) >> 12;
  center = base;
  *cells = 0x30;
  next = &D_1F800024;
  *next = (mathSineFixed(0) * *cells) >> 12;
  base = base + ((mathCosineFixed(0) * *cells) >> 12);
  *(u16 *)0x1F800026 = base;
  *(u16 *)0x1F800028 = 0x200;
  shape = (SVECTOR *)(next - 8);
  vz = 0x200;
  radius = cells;
  do {
    step = i << 8;
    shape[0].vx = 0;
    shape[0].vy = (s16)center;
    shape[0].vz = vz;
    shape[1].vx = shape[2].vx;
    shape[1].vy = shape[2].vy;
    shape[1].vz = vz;
    shape[2].vx = (mathSineFixed(step) * *radius) >> 12;
    shape[2].vy = (s16)(center + ((mathCosineFixed(step) * *radius) >> 12));
    shape[2].vz = vz;

    prim = (POLY_G3 *)g_PrimCursor;
    seedTrianglePrimitive(prim);
    SetSemiTrans(prim, 1);
    RotTransPers3(shape, shape + 1, shape + 2, (long *)&prim->x0,
                  (long *)&prim->x1, (long *)&prim->x2, &depth, &flag);

    *(radius + 3) = g_battle_work[0x0A] * 3;
    prim->r0 = *(radius + 3);
    prim->g0 = *(radius + 3);
    prim->b0 = *(radius + 3);
    prim->r1 = 1;
    prim->g1 = 1;
    prim->b1 = 1;
    prim->r2 = 1;
    prim->g2 = 1;
    prim->b2 = 1;
    appendRenderPrim(5, 0x1C);
    i++;
  } while (i < 0x11);

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    graph = 0x25;
  } else {
    graph = 0x15;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, graph, 0);
  appendRenderPrim(5, 0xC);
}
