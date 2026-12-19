#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work. The body re-forms the cell with its own lui/lw pair for
 * each of its three reads: before the opening linkGridPrimitive link, for work byte
 * 0xA, and before the closing linkGridPrimitive link. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad radius halfword at 0x1F800000. The original forms its address as
 * one lui/addiu pair, keeps that base in a saved register across all eight
 * rotator calls, publishes the constant 0x100 through it and re-reads the cell
 * with a signed halfword load before each product. */
extern s16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */

/* Scratchpad tint halfword at 0x1F80000A, published once from work byte 0xA
 * shifted left three and read back three times as the quad colour bytes. The
 * original re-forms the cell address for every store and load, never through a
 * live base register, so the cell keeps its own absolute symbol. */
extern u16 scratchpadCentreXState; /* @source 0x1F80000A @kind data */

/* Scratchpad shape base at 0x1F800014: the four SVECTOR corners projected by
 * RotTransPers4. The original forms the address of this cell once into a saved
 * register and writes every corner x lane through that base with displacements
 * 0, 8, 0x10 and 0x18, while each corner y and depth halfword is stored through
 * the absolute scratchpad address form used below. */
extern u16 scratchpadVectors; /* @source 0x1F800014 @kind data */

/* Shared rotation samplers of the main executable: both return the sample of a
 * 12-bit angle in the fixed-point scale the shift-right-twelve products below
 * divide by. */
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 */

/* Shared primitive linker: resolves the work-object projection pair, links a
 * primitive at g_PrimCursor with the given kind and advances the cursor by the
 * given size. This body links a 0xC-byte draw-mode packet and a 0x28-byte
 * textured quad at work words 0x34 and 0x38 with kind 2. */
extern void linkGridPrimitive(s32 x, s32 y, s32 kind, s32 size); /* @source 0x80155A08 */

/* Shared graphics-type query used to select the draw-mode texture page. */
extern s32 GetGraphType(void); /* @source 0x8017B2B4 */

/* @source 0x801F0218
 * @behavior Overlay drawing routine of this payload with no pointer word
 *           naming it: no word of either handler-pointer run addresses this
 *           span, so it is reached only by the call site of
 *           callDrawTransformedPop inside that routine's matrix stack. It reads
 *           the graphics type twice and selects the draw-mode texture page 0xA5
 *           when either answer is 1 or 2 and 0x35 otherwise, then seeds
 *           SetDrawMode on g_PrimCursor with dfe 0 and dtd 1 and links a
 *           0xC-byte packet at work-object words 0x34 and 0x38 with kind 2
 *           through linkGridPrimitive. It takes g_PrimCursor as a POLY_FT4, seeds
 *           it with SetPolyFT4 and marks it semi-transparent, publishes 0x100
 *           into the scratchpad halfword at 0x1F800000 and work byte 0xA shifted
 *           left three into the halfword at 0x1F80000A, and fills the four
 *           scratchpad vectors at 0x1F800014: each corner takes the 0x801783C8
 *           sample scaled by the radius shifted right twelve as vx and the
 *           0x801782FC sample scaled the same way as vy, with the corner angles
 *           0x200, 0x600, 0xE00 and 0xA00 and every vz zero. It selects texture
 *           page GetTPage(0, 1, 0x340, 0x100) and clut GetClut(0, 0x1E2) and
 *           writes the fixed 0x20-by-0x20 uv window at (0, 0x80), colours the
 *           single POLY_FT4 colour triplet from the unsigned halfword at
 *           0x1F80000A with a fresh load per store, projects the four vectors
 *           with RotTransPers4, and links the 0x28-byte polygon at the same
 *           work words with kind 2. The 0x40-byte frame keeps $ra, $s2, $s1 and
 *           $s0; it takes no arguments, returns nothing and writes no state
 *           outside the scratchpad cells and the primitives it emits.
 *           Representation notes: a plain local shape pointer assigned before
 *           the seeds folded the later corner x stores to symbol+offset
 *           immediates and added 12 bytes, while a declaration initializer or
 *           an assignment in both graph-type arms kept the base offsets but
 *           moved the base load ahead of the first rotator call; the direct
 *           cast corner expressions are the spelling that kept both the base
 *           register and the original load point. A plain member clut store
 *           hoisted the UV and colour group above the GetClut call, and the
 *           volatile field store kept it at its call.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderFixedTexturedQuad(void) {
  POLY_FT4 *primitive;
  s16 *scale;
  u8 *work;
  s32 graph;
  long depth;
  long flag;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    graph = 0xA5;
  } else {
    graph = 0x35;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, graph, 0);
  linkGridPrimitive(*(s32 *)(g_battle_work + 0x34), *(s32 *)(g_battle_work + 0x38),
                2, 0xC);

  primitive = (POLY_FT4 *)g_PrimCursor;
  SetPolyFT4(primitive);
  SetSemiTrans(primitive, 1);

  work = g_battle_work;
  scale = &scratchpadTypeFlagsTable;
  *scale = 0x100;
  scratchpadCentreXState = work[0xA] << 3;

  ((SVECTOR *)&scratchpadVectors)[0].vx = (mathCosineFixed(0x200) * *scale) >> 12;
  SPAD_REF(s16, 0x16u) = (mathSineFixed(0x200) * *scale) >> 12;
  SPAD_REF(s16, 0x18u) = 0;
  ((SVECTOR *)&scratchpadVectors)[1].vx = (mathCosineFixed(0x600) * *scale) >> 12;
  SPAD_REF(s16, 0x1Eu) = (mathSineFixed(0x600) * *scale) >> 12;
  SPAD_REF(s16, 0x20u) = 0;
  ((SVECTOR *)&scratchpadVectors)[2].vx = (mathCosineFixed(0xE00) * *scale) >> 12;
  SPAD_REF(s16, 0x26u) = (mathSineFixed(0xE00) * *scale) >> 12;
  SPAD_REF(s16, 0x28u) = 0;
  ((SVECTOR *)&scratchpadVectors)[3].vx = (mathCosineFixed(0xA00) * *scale) >> 12;
  SPAD_REF(s16, 0x2Eu) = (mathSineFixed(0xA00) * *scale) >> 12;
  SPAD_REF(s16, 0x30u) = 0;

  primitive->tpage = GetTPage(0, 1, 0x340, 0x100);
  *(volatile u16 *)&primitive->clut = GetClut(0, 0x1E2);

  primitive->u0 = 0;
  primitive->v0 = 0x80;
  primitive->u1 = 0x20;
  primitive->v1 = 0x80;
  primitive->u2 = 0;
  primitive->v2 = 0xA0;
  primitive->u3 = 0x20;
  primitive->v3 = 0xA0;

  primitive->r0 = scratchpadCentreXState;
  primitive->g0 = scratchpadCentreXState;
  primitive->b0 = scratchpadCentreXState;

  RotTransPers4((SVECTOR *)&scratchpadVectors, (SVECTOR *)&scratchpadVectors + 1,
                (SVECTOR *)&scratchpadVectors + 2, (SVECTOR *)&scratchpadVectors + 3,
                (long *)&primitive->x0, (long *)&primitive->x1,
                (long *)&primitive->x2, (long *)&primitive->x3, &depth,
                &flag);

  linkGridPrimitive(*(s32 *)(g_battle_work + 0x34), *(s32 *)(g_battle_work + 0x38),
                2, 0x28);
}
