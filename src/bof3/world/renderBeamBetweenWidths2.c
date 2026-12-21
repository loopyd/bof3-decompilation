#include "bof3/bof3.h"

/* Pointer cell of the work record this overlay publishes and every record
 * handler of the target reads. This body reads work byte 6 to select the shade
 * triple of both near vertex pairs and the words at 0x34 and 0x38 as the
 * fixed-point position pair handed to the primitive linker.
 * @source 0x1F800044 @kind bss
 */
extern u8* D_1F800044;

/* Shared primitive cursor of the main executable, the primitive the first of
 * the two quads is seeded in; the second quad is the same 0x24-byte object
 * copied one size class further on.
 * @source 0x8014598C @kind unknown
 */
extern u8* g_PrimCursor;

/* Shade triple of the overlay drawing table this payload carries at
 * 0x801F442C: three consecutive bytes per shade row, selected by work byte 6
 * times three, of which 0x801F442C is the red member, 0x801F442D the green and
 * 0x801F442E the blue. The three members bind at their own addresses, which
 * are the three loads the table base reaches, and the four far vertex shades
 * of a quad stay black.
 * @source 0x801F442C @kind data
 */
extern u8 shadeTripleTable[];
/* @source 0x801F442D @kind data */
extern u8 D_801F442D[];
/* @source 0x801F442E @kind data */
extern u8 D_801F442E[];

/* Shared primitive linker of the main executable at 0x80155A08: the record's
 * fixed-point position pair, the ordering kind and the primitive size class.
 */
extern void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */
/* Shared rotator pair at 0x801782FC and 0x801783C8. This body takes the
 * 0x801783C8 sample for the x displacement and the 0x801782FC sample for the y
 * displacement of every spoke of both quads. */
extern s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* @source 0x801F36DC
 * @behavior Overlay gouraud quad emitter of the payload. Its only in-image
 *           reference is the `jal` at 0x801F3490 inside the pair connector at
 *           0x801F3288, which passes the line packet's two screen pairs as the
 *           near screen pairs, the two converted extents as the half widths
 *           and the shared heading phased a quarter turn and three quarter
 *           turns. It seeds two 0x24-byte POLY_G4 objects in the shared cursor
 *           through SetPolyG4 and marks each semi-transparent: the first
 *           object takes the two near vertices as passed, lays its own two far
 *           vertices a half width along the sine and cosine of the passed
 *           phases shifted right 12, and the second object is a copy of the
 *           first whose far vertices are exchanged between the two phases
 *           stepped by 0x800. Every near vertex pair is tinted from the three
 *           bytes work byte 6 times three selects in the 0x801F442C shade run
 *           and the far vertex pairs stay black, and each quad is appended to
 *           the ordering table through linkGridPrimitive with size class 1 and
 *           size 0x24. Takes the two near screen pairs, their signed half
 *           widths and their unsigned phases and returns nothing; its 0x68-byte
 *           frame keeps $ra at 0x64, $fp with $s7..$s0 at 0x60..0x40 and the
 *           six halfword spill homes at 0x10..0x38.
 *
 *           Shape evidence: a little-endian word compare of this 0x3A0-byte
 *           span against the payloads under out/binaries finds the same body at
 *           0x801F3040 of World04/Area168/13, differing in exactly the shade run
 *           addresses (shadeTripleTable/2D/2E here, 0x801F4B2C/2D/2E there) and the
 *           draw-pair word offsets (+0x34/+0x38 here, +0x0C/+0x10 there), so
 *           the spans are not byte-identical and clone was declined; that
 *           target's exact lift renderBeamBetweenWidths supplied the statement
 *           order, the pointer-local spelling and the reload points.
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
  prim->r0 = shadeTripleTable[(u16)(D_1F800044[6] * 3)];
  prim->g0 = D_801F442D[(u16)(D_1F800044[6] * 3)];
  prim->b0 = D_801F442E[(u16)(D_1F800044[6] * 3)];
  prim->r1 = shadeTripleTable[(u16)(D_1F800044[6] * 3)];
  prim->g1 = D_801F442D[(u16)(D_1F800044[6] * 3)];
  prim->b1 = D_801F442E[(u16)(D_1F800044[6] * 3)];
  prim->r2 = 0;
  prim->g2 = 0;
  prim->b2 = 0;
  prim->r3 = 0;
  prim->g3 = 0;
  prim->b3 = 0;
  linkGridPrimitive(FIELD_REF(s32, D_1F800044, 0x34u),
                FIELD_REF(s32, D_1F800044, 0x38u), 1, 0x24);
  prim++;
  *prim = prim[-1];
  prim->x2 = x0 + ((width0 * mathCosineFixed(ang0 + 0x800)) >> 12);
  prim->y2 = y0 + ((width0 * mathSineFixed(ang0 + 0x800)) >> 12);
  prim->x3 = x1 + ((width1 * mathCosineFixed(ang1)) >> 12);
  prim->y3 = y1 + ((width1 * mathSineFixed(ang1)) >> 12);
  linkGridPrimitive(FIELD_REF(s32, D_1F800044, 0x34u),
                FIELD_REF(s32, D_1F800044, 0x38u), 1, 0x24);
}
