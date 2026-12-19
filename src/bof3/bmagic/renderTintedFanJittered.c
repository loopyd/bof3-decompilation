#include "bof3/bof3.h"
#include "gpu/prim.h"
#include <stdlib.h>

/* Scratchpad work-record pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work. The original re-materialises the cell with its own
 * lui/lw pair at every use, so the constant-address accesses below read it by
 * name instead of holding one address across a call. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad radius cell at 0x1F800000. The original stores it as a word with
 * the absolute-constant form and reaches it inside the loop through the
 * pointer `radius`, which it builds once before the loop. The generated
 * undefined_syms_auto.txt row for 0x1F800000 covers the name. */
extern s32 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */

/* Shared primitive seed helper at 0x8017A97C, called on the fresh cursor
 * primitive before this body writes its fields. It keeps its raw name and the
 * generated undefined_funcs_auto.txt row for that address. */
extern void seedTrianglePrimitive(void *arg0); /* @source 0x8017A97C */

/* Shared phase samplers at 0x801782FC and 0x801783C8: both return the sample
 * of a 12-bit phase in the same fixed-point scale as the `>> 12` products
 * below. This body takes the 0x801782FC sample for both vertex x sums and the
 * 0x801783C8 sample for both vertex y sums. */
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 */

/* Shared grid-cell primitive linker: it takes the record word pair 0x34 and
 * 0x38, the kind and the packet size, links the primitive at g_PrimCursor and
 * advances the cursor by that size, which is why this body links a 0xC-byte
 * draw-mode packet once and then one 0x1C-byte POLY_G3 packet per triangle. */
extern void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* Shared graphic-type query used for the draw-mode tpage argument. */
s32 GetGraphType(void); /* @source 0x8017B2B4 */

/* @source 0x801EFC74
 * @behavior Draws eight semi-transparent Gouraud fan triangles around the
 *           screen centre the work record keeps at halfwords 0x2E and 0x30.
 *           It first seeds the scratchpad radius word at 0x1F800000 with work
 *           byte 0xA shifted left two plus the low three bits of rand, picks
 *           the 0xA5 texture page when GetGraphType returns 1 or 2 and 0x35
 *           otherwise, and links one 0xC-byte draw-mode packet at the record
 *           word pair 0x34 and 0x38.
 *
 *           Each of the eight iterations takes the fresh cursor primitive,
 *           seeds it through 0x8017A97C, turns semi-transparency on, writes
 *           the centre as vertex zero, and fills the two rim vertices from the
 *           radius cell scaled by the 0x801782FC x and 0x801783C8 y samples at
 *           the phases index shifted left nine and the next index shifted left
 *           nine, each product shifted right twelve and added to the record
 *           screen pair. The centre colour channels are work byte 0xA times
 *           eight, eight and six while both rim vertices stay white, and the
 *           iteration ends by linking one 0x1C-byte POLY_G3 packet. It takes no
 *           arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderTintedFanJittered(void) {
  POLY_G3 *primitive;
  s32 *radius;
  s32 phase;
  s32 tpage;
  s32 i;

  scratchpadTypeFlagsTable = (rand() & 7) + g_battle_work[0xA] * 4;
  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0xA5;
  } else {
    tpage = 0x35;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, tpage, 0);
  i = 0;
  radius = &scratchpadTypeFlagsTable;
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

    primitive->r0 = g_battle_work[0xA] * 8;
    primitive->g0 = g_battle_work[0xA] * 8;
    primitive->b0 = g_battle_work[0xA] * 6;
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
