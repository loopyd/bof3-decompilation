#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-record pointer cell, bound by this target's map. The
 * original re-materialises the cell address and reloads the published pointer
 * once per tint lookup, because the colour stores between them may alias the
 * cell. */
extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind unknown */

/* Three-byte tint record run at 0x801F4D5C, the head of this overlay's
 * textbin data row: the original scales the work record's byte +0x06 by three
 * and reads the three bytes as one colour, so the entries are three bytes
 * wide with no padding. */
typedef struct World01Area048Tint {
  u8 r;
  u8 g;
  u8 b;
} World01Area048Tint;

/* @source 0x801F4D5C @kind data */
extern World01Area048Tint tableLineColors[];

/* Shared phase samplers at 0x801782FC and 0x801783C8: the sine and cosine
 * samples of a 12-bit phase in the fixed-point scale the >> 12 products below
 * undo. This body takes the 0x801783C8 sample for the x displacement and the
 * 0x801782FC sample for the y displacement of every far vertex. */
extern s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* Primitive appender of the main executable, called with size class 3 and the
 * 0x24-byte POLY_G4 packet each connector quad occupies. */
extern void appendRenderPrim(u32 sizeClass, u32 primitiveSize); /* @source 0x8014E5A0 */

/* @source 0x801F3434
 * @behavior Gouraud connector emitter of this overlay, called with the two
 *           screen points, a signed half width and an unsigned phase for each
 *           end. It seeds a 0x24-byte POLY_G4 in the shared primitive cursor
 *           g_PrimCursor through SetPolyG4 and marks it semi-transparent: the
 *           first quad takes the two passed centres as its first two vertices,
 *           puts its third vertex a half width along the sine and cosine of
 *           the first phase shifted right twelve, and its fourth vertex a
 *           half width along the second phase stepped by 0x800. Both near
 *           vertices are tinted from the three-byte record that work byte
 *           +0x06 times three selects in the 0x801F4D5C run; the two far
 *           vertices stay black. The quad is appended through
 *           appendRenderPrim at size class 3 and size 0x24, copied one size
 *           class further on by a whole-object assignment, and its two far
 *           vertices are rewritten as the same spokes turned half a turn
 *           round: the first centre with the first phase plus 0x800 and the
 *           second centre with the bare second phase. The copy is appended
 *           the same way. Takes eight arguments (u16 x0, y0, s16 width0, u16
 *           ang0, u16 x1, y1, s16 width1, u16 ang1), returns nothing and keeps
 *           a 0x68-byte frame with $ra at +0x64, $fp and $s7..$s0 below it, and
 *           the six halfword spill homes at 0x10..0x38.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderBeamBetweenWidths(
    u16 x0, u16 y0, s16 width0, u16 ang0, u16 x1, u16 y1, s16 width1,
    u16 ang1) {
  POLY_G4* prim;

  prim = (POLY_G4*)g_PrimCursor;
  SetPolyG4(prim);
  SetSemiTrans(prim, 1);
  prim->x0 = x0;
  prim->y0 = y0;
  prim->x1 = x1;
  prim->y1 = y1;
  prim->x2 = x0 + ((width0 * mathCosineFixed(ang0)) >> 12);
  prim->y2 = y0 + ((width0 * mathSineFixed(ang0)) >> 12);
  prim->x3 = x1 + ((width1 * mathCosineFixed(ang1 + 0x800)) >> 12);
  prim->y3 = y1 + ((width1 * mathSineFixed(ang1 + 0x800)) >> 12);
  prim->r0 = tableLineColors[scratchpadWorkPointer[6]].r;
  prim->g0 = tableLineColors[scratchpadWorkPointer[6]].g;
  prim->b0 = tableLineColors[scratchpadWorkPointer[6]].b;
  prim->r1 = tableLineColors[scratchpadWorkPointer[6]].r;
  prim->g1 = tableLineColors[scratchpadWorkPointer[6]].g;
  prim->b1 = tableLineColors[scratchpadWorkPointer[6]].b;
  prim->r2 = 0;
  prim->g2 = 0;
  prim->b2 = 0;
  prim->r3 = 0;
  prim->g3 = 0;
  prim->b3 = 0;
  appendRenderPrim(3, 0x24);
  prim++;
  *prim = prim[-1];
  prim->x2 = x0 + ((width0 * mathCosineFixed(ang0 + 0x800)) >> 12);
  prim->y2 = y0 + ((width0 * mathSineFixed(ang0 + 0x800)) >> 12);
  prim->x3 = x1 + ((width1 * mathCosineFixed(ang1)) >> 12);
  prim->y3 = y1 + ((width1 * mathSineFixed(ang1)) >> 12);
  appendRenderPrim(3, 0x24);
}
