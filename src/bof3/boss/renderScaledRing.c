#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Work-object pointer cell in scratchpad: the battle code publishes this
 * overlay work record here and the renderer reads its centre pair through this
 * cell inside every step of the triangle loop. */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and its battle overlays read back. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* This payload's colour table at 0x800C2640: three byte lanes selected by the
 * current enemy work record byte 0xF0 minus eight, times three. */
extern u8 stateStepDataTable[]; /* @source 0x800C2640 @kind data */
extern u8 D_800C2641[]; /* @source 0x800C2641 @kind data */
extern u8 D_800C2642[]; /* @source 0x800C2642 @kind data */

/* Shared primitive seed helper at 0x8017A97C, called on the fresh cursor
 * primitive of every step before this body writes its fields. */
extern void seedTrianglePrimitive(void *primitive); /* @source 0x8017A97C */

/* Shared phase samplers at 0x801782FC and 0x801783C8: the sine and cosine
 * samples of a 12-bit phase in the fixed-point scale the products below shift
 * right twelve to undo. */
extern s32 mathSineFixed(s32 phase); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 phase); /* @source 0x801783C8 */
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 */

/* @source 0x800C236C
 * @behavior Overlay renderer at 0x800C236C, called by shrinkScaleHandOff with
 * work byte +9 as the ring scale: it first fills a 64-entry stack pair array by
 * taking mathSineFixed and mathCosineFixed at phase i << 7, multiplying each
 * sample by the unsigned byte argument and shifting the product right twelve.
 * It then takes GetTPage(0, 0, 0x3C0, 0), arms SetDrawMode on g_PrimCursor
 * with dfe 0, dtd 0 and no texture window, queues the 0xC-byte draw-mode
 * packet on output list 3, and loops 64 times over the same work record: each
 * iteration takes g_PrimCursor, seeds a POLY_G3 through seedTrianglePrimitive, sets the
 * first vertex colour to 0xFF and vertices 1 and 2 to the three bytes of the
 * entry the current enemy work record byte 0xF0 minus eight selects from
 * 0x800C2640, 0x800C2641 and 0x800C2642, reads the centre pair from work
 * halfwords +0x2E and +0x30, places the centre at vertex 0, the centre plus
 * pair entry i at vertex 1, the centre plus entry (i + 1) & 0x1F at vertex 2,
 * marks the primitive semi-transparent with 1 and queues the 0x1C-byte
 * triangle on output list 3. Returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderScaledRing(u8 scale) {
  s32 vertices[64][2];
  POLY_G3 *primitive;
  u8 *work;
  s32 phase;
  s32 colorIndex;
  s32 colorOffset;
  u16 tpage;
  u8 i;

  i = 0;
  do {
    phase = i << 7;
    vertices[i][0] = (mathSineFixed(phase) * scale) >> 12;
    vertices[i][1] = (mathCosineFixed(phase) * scale) >> 12;
    i++;
  } while (i < 0x40);

  tpage = GetTPage(0, 0, 0x3C0, 0);
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0, tpage, 0);
  GpuAppendPrim(3, 0xC);

  i = 0;
  do {
    primitive = (POLY_G3 *)g_PrimCursor;
    seedTrianglePrimitive(primitive);
    primitive->r0 = 0xFF;
    primitive->g0 = 0xFF;
    primitive->b0 = 0xFF;
    colorIndex = battleCurrentEnemyWork[0xF0];
    colorIndex -= 8;
    colorOffset = colorIndex * 3;
    primitive->r1 = stateStepDataTable[colorOffset];
    colorIndex = battleCurrentEnemyWork[0xF0];
    colorIndex -= 8;
    colorOffset = colorIndex * 3;
    primitive->g1 = D_800C2641[colorOffset];
    colorIndex = battleCurrentEnemyWork[0xF0];
    colorIndex -= 8;
    colorOffset = colorIndex * 3;
    primitive->b1 = D_800C2642[colorOffset];
    colorIndex = battleCurrentEnemyWork[0xF0];
    colorIndex -= 8;
    colorOffset = colorIndex * 3;
    primitive->r2 = stateStepDataTable[colorOffset];
    colorIndex = battleCurrentEnemyWork[0xF0];
    colorIndex -= 8;
    colorOffset = colorIndex * 3;
    primitive->g2 = D_800C2641[colorOffset];
    colorIndex = battleCurrentEnemyWork[0xF0];
    colorIndex -= 8;
    colorOffset = colorIndex * 3;
    primitive->b2 = D_800C2642[colorOffset];
    work = D_1F800044;
    primitive->x0 = *(u16 *)(work + 0x2E);
    primitive->y0 = *(u16 *)(work + 0x30);
    primitive->x1 = *(u16 *)(work + 0x2E) + vertices[i][0];
    primitive->y1 = *(u16 *)(work + 0x30) + vertices[i][1];
    primitive->x2 = *(u16 *)(work + 0x2E) + vertices[(i + 1) & 0x1F][0];
    primitive->y2 = *(u16 *)(work + 0x30) + vertices[(i + 1) & 0x1F][1];
    SetSemiTrans(primitive, 1);
    GpuAppendPrim(3, 0x1C);
    i++;
  } while (i < 0x40);
}
