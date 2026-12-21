#include "bof3/bof3.h"
#include "gpu/prim.h"

extern int rand(void);

/* Scratchpad work-record pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. The original re-materialises the cell with its own
 * lui/lw pair at every use, so each access below reads the named cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad halfword at 0x1F800000, the signed radius this body scales every
 * sampled offset by. The seed store takes the absolute-constant form while the
 * loop reads the halfword through the base register built once before the
 * loop, so the cell is declared here and addressed by pointer below. */
extern u16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */

/* Shared primitive seed helper at 0x8017A97C, called on the fresh cursor
 * primitive before this body writes its fields; the generated funcs map binds
 * the address. */
void seedTrianglePrimitive(void *arg0); /* @source 0x8017A97C */

/* Shared grid-cell primitive linker at 0x80155A08: it links the primitive at
 * g_PrimCursor under the handed ordering-table pair and kind and advances the
 * cursor by the handed size, which is why each loop iteration reloads
 * g_PrimCursor. */
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* Shared phase samplers at 0x801782FC and 0x801783C8: the sine and cosine
 * samples of a 12-bit phase in the fixed-point scale the >> 12 products below
 * undo. This body takes the 0x801782FC sample for the vertex x sums and the
 * 0x801783C8 sample for the vertex y sums. */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* Shared graphic-type query used for the draw-mode tpage argument. */
s32 GetGraphType(void);

/* Shape evidence: the original-byte range 0x801F00C4..0x801F0340 compares
 * instruction for instruction against the sibling drawing step of
 * emi/bmagic/magic097/03 at 0x801F083C, whose source is
 * src/bof3/bmagic/renderFanTintedJittered.c; the only differing words are the
 * carried tint multipliers, fifteen and twelve here against twelve and ten
 * there, which is why this body is 0x27C bytes where that sibling is 0x284.
 * The sibling is therefore shape evidence, not a byte-identical clone. */
/* @source 0x801F00C4
 * @behavior Battle-magic drawing step of this overlay. It takes no arguments
 *           and returns nothing. It first seeds the scratchpad halfword at
 *           0x1F800000 with the low three bits of rand plus four times work
 *           byte 0x0A, the signed radius every sampled offset is scaled by.
 *           It chooses the draw-mode tpage argument 0xA5 when GetGraphType
 *           returns 1 or 2 and 0x35 otherwise, seeds SetDrawMode at
 *           g_PrimCursor with dfe 0 and dtd 1 and a zero fifth argument, clears
 *           the triangle counter, takes the scratchpad halfword address as the
 *           signed radius base, and links the 0xC-byte draw-mode packet at the
 *           work record words 0x34 and 0x38 with kind 2. Then it runs eight
 *           iterations of one POLY_G3 triangle each: every iteration takes a
 *           fresh g_PrimCursor primitive, stamps it through seedTrianglePrimitive and
 *           marks it semi-transparent, puts the work halfwords 0x2E and 0x30
 *           into primitive halfwords 0x08 and 0x0A as the shared centre vertex,
 *           adds the mathSineFixed and mathCosineFixed samples of the counter
 *           shifted left 9, scaled by the signed radius cell and shifted right
 *           12, into primitive halfwords 0x10 and 0x12, increments the counter,
 *           adds the same two samples of the incremented counter into primitive
 *           halfwords 0x18 and 0x1A, so neighbouring triangles meet at the
 *           shared sample and the eight span the whole turn, writes fifteen
 *           times work byte 0x0A into colour bytes 0x04 and 0x05 and twelve
 *           times work byte 0x0A into byte 0x06 for the tinted centre vertex,
 *           writes one into bytes 0x0C, 0x0D, 0x0E, 0x14, 0x15 and 0x16 for the
 *           near-black rim vertices, and links the 0x1C-byte POLY_G3 packet at
 *           the work record words 0x34 and 0x38 with kind 2 until the counter
 *           reaches eight. It keeps a 0x30-byte frame with ra at 0x2C, the four
 *           saved registers 0x18 to 0x28 and the fifth draw-mode argument at
 *           0x10, and writes no state outside the radius cell, the cursor and
 *           the primitives it emits.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderFanTintedJittered(void) {
  POLY_G3 *primitive;
  s16 *radius;
  s32 phase;
  s32 tpage;
  s32 i;

  *(u16 *)0x1F800000 = (rand() & 7) + g_battle_work[0xA] * 4;
  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0xA5;
  } else {
    tpage = 0x35;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, tpage, 0);
  i = 0;
  radius = (s16 *)&scratchpadTypeFlagsTable;
  linkGridPrimitive(FIELD_REF(s32, g_battle_work, 0x34u),
                FIELD_REF(s32, g_battle_work, 0x38u), 2, 0xC);

  do {
    primitive = (POLY_G3 *)g_PrimCursor;
    seedTrianglePrimitive(primitive);
    SetSemiTrans(primitive, 1);
    primitive->x0 = FIELD_REF(u16, g_battle_work, 0x2Eu);
    primitive->y0 = FIELD_REF(u16, g_battle_work, 0x30u);
    phase = i << 9;
    primitive->x1 =
        FIELD_REF(u16, g_battle_work, 0x2Eu) +
        ((mathSineFixed(phase) * *radius) >> 12);
    primitive->y1 =
        FIELD_REF(u16, g_battle_work, 0x30u) +
        ((mathCosineFixed(phase) * *radius) >> 12);
    i++;
    phase = i << 9;
    primitive->x2 =
        FIELD_REF(u16, g_battle_work, 0x2Eu) +
        ((mathSineFixed(phase) * *radius) >> 12);
    primitive->y2 =
        FIELD_REF(u16, g_battle_work, 0x30u) +
        ((mathCosineFixed(phase) * *radius) >> 12);

    primitive->r0 = g_battle_work[0xA] * 15;
    primitive->g0 = g_battle_work[0xA] * 15;
    primitive->b0 = g_battle_work[0xA] * 12;
    primitive->r1 = 1;
    primitive->g1 = 1;
    primitive->b1 = 1;
    primitive->r2 = 1;
    primitive->g2 = 1;
    primitive->b2 = 1;

    linkGridPrimitive(FIELD_REF(s32, g_battle_work, 0x34u),
                  FIELD_REF(s32, g_battle_work, 0x38u), 2, 0x1C);
  } while (i < 8);
}
