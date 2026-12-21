#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad radius cell at 0x1F800000. The body seeds it through a pointer
 * local it then keeps for the signed radius sample the two rotator products
 * scale, and it reads the shade cell three halfwords further on through the
 * same base at offset 0x6. */
extern u16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work. The original re-reads the cell for every vertex sum and
 * once for the shade seed, because the rotator calls sit between them. Work
 * halfwords 0x2E and 0x30 are the centre pair every triangle fans around and
 * work byte 0x09 scales the shade. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared primitive seed helper: the fan seeds a fresh g_PrimCursor gouraud
 * triangle through it before enabling semi-transparency. No in-image symbol
 * names 0x8017A97C, so it keeps its address name. */
extern void seedTrianglePrimitive(void *arg0); /* @source 0x8017A97C */

/* Shared phase samplers: both return the sample of a 12-bit phase in the same
 * fixed-point scale as the `>> 12` products below. Each triangle takes the
 * 0x801782FC sample for its x vertices and the 0x801783C8 sample for its y
 * vertices, and the phase steps by 0x200 per triangle, so eight triangles close
 * the 0x1000 circle. */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* Shared graphic-type query used for the draw-mode page argument. */
s32 GetGraphType(void);

/* PsyQ random generator at 0x8017E3D4, bound through this target's generated
 * undefined-funcs row and declared the way the other bmagic sources declare it.
 * Only the low two bits of its result reach the radius cell. */
extern int rand(void);

/* @source 0x801F075C
 * @behavior Draws a translucent fan of eight gouraud triangles around the work
 *           object's centre pair. Its only in-image reference is the jal at
 *           0x801F04F0 inside callDispatchStepService, which runs while the
 *           work object's byte 0 is non-zero; the body reads no incoming
 *           register, so it takes no arguments and returns nothing.
 *           It selects the draw-mode texture page 0xA5 when the shared graphic
 *           type is 1 or 2 and 0x35 otherwise, links a 0xC-byte draw-mode packet
 *           through SetDrawMode at g_PrimCursor with dfe 0 and dtd 1, then links
 *           a 0xC-byte primitive of the same kind at ordering-table slot 3.
 *           It seeds the scratchpad radius halfword 0x1F800000 with the low two
 *           bits of rand() plus 0x1C and the shade halfword 0x1F800006 with work
 *           byte 0x09 times six, and keeps a pointer to the radius cell for the
 *           signed radius every vertex sum scales.
 *           Each of the eight passes loads a fresh g_PrimCursor primitive, seeds
 *           it through seedTrianglePrimitive and marks it semi-transparent, copies the
 *           work centre pair at 0x2E and 0x30 into the first vertex, and then
 *           samples the rim at phase i << 9 and at (i + 1) << 9 through the two
 *           rotators, adding the scaled samples shifted right twelve to the same
 *           centre pair for the second and third vertices. All three colour
 *           channels of the first vertex read the shade cell back, one read per
 *           channel, while both remaining colour runs take one local holding 1,
 *           and each 0x1C-byte packet is linked at ordering-table slot 3. The
 *           0x30-byte frame holds the return address and the five saved
 *           registers.
 *
 *           Shape evidence: the fan body follows the same-target siblings
 *           renderAlongQuarterGreen and renderPointHeadingHit and the exact
 *           family lifts renderSixtyRadiusTimes and renderUniformDiscFan, which
 *           seed one pointer local at 0x1F800000 and alias a second pointer to
 *           it before the loop. Measured probe shapes of this body: the cells
 *           pointer assigned and seeded before the loop with literal colour 1
 *           measured 119 of 138 instructions and 548 bytes with the counter and
 *           the cell base exchanged; the same with the seed written through the
 *           absolute cell address measured 134 of 138 at the 552-byte original
 *           size, every remaining difference in the seed store addressing; the
 *           separate seed pointer with the cell alias and the 1 local reached
 *           138 of 138 at 552 bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderShadedCircleFan(void) {
  u16 *radius;
  u16 *cells;
  u8 *primitive;
  s32 i;
  s32 phase;
  s32 graph;
  u8 flag;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    graph = 0xA5;
  } else {
    graph = 0x35;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, graph, 0);
  GpuAppendPrim(3, 0xC);

  i = 0;
  flag = 1;
  radius = &scratchpadTypeFlagsTable;
  *radius = (rand() & 3) + 0x1C;
  SPAD_REF(u16, 0x06u) = g_battle_work[9] * 6;
  cells = radius;

  do {
    primitive = g_PrimCursor;
    seedTrianglePrimitive(primitive);
    SetSemiTrans(primitive, 1);
    *(u16 *)(primitive + 8) = *(u16 *)(g_battle_work + 0x2E);
    *(u16 *)(primitive + 0xA) = *(u16 *)(g_battle_work + 0x30);
    phase = i << 9;
    *(u16 *)(primitive + 0x10) = *(u16 *)(g_battle_work + 0x2E) +
        ((mathSineFixed(phase) * *(s16 *)cells) >> 12);
    *(u16 *)(primitive + 0x12) = *(u16 *)(g_battle_work + 0x30) +
        ((mathCosineFixed(phase) * *(s16 *)cells) >> 12);
    i++;
    phase = i << 9;
    *(u16 *)(primitive + 0x18) = *(u16 *)(g_battle_work + 0x2E) +
        ((mathSineFixed(phase) * *(s16 *)cells) >> 12);
    *(u16 *)(primitive + 0x1A) = *(u16 *)(g_battle_work + 0x30) +
        ((mathCosineFixed(phase) * *(s16 *)cells) >> 12);
    primitive[4] = cells[3];
    primitive[5] = cells[3];
    primitive[6] = cells[3];
    primitive[0xC] = flag;
    primitive[0xD] = flag;
    primitive[0xE] = flag;
    primitive[0x14] = flag;
    primitive[0x15] = flag;
    primitive[0x16] = flag;
    GpuAppendPrim(3, 0x1C);
  } while (i < 8);
}
