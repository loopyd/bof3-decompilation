#include "bof3/bof3.h"

/* Pointer cell of the work record this overlay publishes and every record
 * handler of the target reads. This body does not take the fan centre from it;
 * it reads work byte 6 to select the shade triple of the centre vertex and the
 * words at 0x34 and 0x38 as the fixed-point position pair handed to the
 * primitive linker.
 * @source 0x1F800044 @kind bss
 */
extern u8* D_1F800044;

/* Shared primitive cursor of the main executable, the primitive each of the
 * eight triangles is seeded in.
 * @source 0x8014598C @kind unknown
 */
extern u8* g_PrimCursor;

/* Shade triple of the overlay drawing table this payload carries at 0x801F442C:
 * three consecutive bytes per shade row, selected by work byte 6 times three,
 * of which 0x801F442C is the red member, 0x801F442D the green and 0x801F442E
 * the blue. The three members bind at their own addresses, which are the three
 * loads the table base reaches, and the two far vertex shades of a triangle
 * stay black.
 * @source 0x801F442C @kind data
 */
extern u8 shadeTripleTable[];
/* @source 0x801F442D @kind data */
extern u8 D_801F442D[];
/* @source 0x801F442E @kind data */
extern u8 D_801F442E[];

/* Shared primitive seeder of the main executable the gouraud-triangle emitters
 * of the payload call with the fresh cursor primitive; 0x8017A97C carries the
 * body type of this family, and the semi-transparency comes from the shared
 * SetSemiTrans beside it. */
extern void seedTrianglePrimitive(void* arg0); /* @source 0x8017A97C */
/* Shared primitive linker of the main executable at 0x80155A08: the record's
 * fixed-point position pair, the ordering kind and the primitive size class. */
extern void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */
/* Shared rotator pair at 0x801782FC and 0x801783C8. This body takes the
 * 0x801783C8 sample for the x displacement and the 0x801782FC sample for the y
 * displacement of both spoke vertices. */
extern s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* @source 0x801F3504
 * @behavior Overlay gouraud triangle wheel of the payload, called with the
 *           centre screen pair, the signed half width and the unsigned
 *           starting phase of the eight-spoke fan. It seeds the shared cursor
 *           eight times: each triangle takes the centre pair as its vertex 0,
 *           lays vertex 1 on the sine and cosine of the current phase times the
 *           half width shifted right 12 around that centre, steps the phase by
 *           0x100, lays vertex 2 the same way on the stepped phase, tints the
 *           centre vertex from the three bytes work byte 6 times three selects
 *           in the 0x801F442C shade run, leaves both far vertex shades black,
 *           and appends the 0x1C-byte POLY_G3 object through linkGridPrimitive with
 *           size class 1 and size 0x1C. Takes no arguments beyond those four
 *           and returns nothing; its 0x30-byte frame keeps $ra at 0x2C and
 *           $s6..$s0 at 0x28..0x10. No `jal` and no pointer word of this
 *           payload names the address, so its caller and the four structural
 *           argument roles stay unnamed.
 *
 *           Shape evidence: a little-endian word compare of this 0x1D8-byte
 *           span against the payloads under out/binaries finds the same body
 *           minus 0x10 bytes of frame at 0x801F302C of World01/Area048/13 and
 *           at 0x801F4DF0 of World03/Area148/13, differing only in the shade run
 *           addresses, the linked packet size class word and the draw-pair word
 *           offsets, so the spans are not byte-identical and clone was declined;
 *           the World03/Area148/13 lift renderTriangleAroundTinted supplied the
 *           declaration style, the POLY_G3 fan idiom and the call shapes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderTriangleAroundTinted(
    s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
  POLY_G3* prim;
  s16 amp;
  u8 i;

  i = 0;
  amp = arg2;
  do {
    prim = (POLY_G3*)g_PrimCursor;
    seedTrianglePrimitive(prim);
    SetSemiTrans(prim, 1);
    prim->x0 = arg0;
    prim->y0 = arg1;
    prim->x1 = arg0 + ((amp * mathCosineFixed(arg3 & 0xFFFF)) >> 12);
    prim->y1 = arg1 + ((amp * mathSineFixed(arg3 & 0xFFFF)) >> 12);
    arg3 += 0x100;
    prim->x2 = arg0 + ((amp * mathCosineFixed(arg3 & 0xFFFF)) >> 12);
    prim->y2 = arg1 + ((amp * mathSineFixed(arg3 & 0xFFFF)) >> 12);
    prim->r0 = shadeTripleTable[D_1F800044[6] * 3];
    prim->g0 = D_801F442D[D_1F800044[6] * 3];
    prim->b0 = D_801F442E[D_1F800044[6] * 3];
    FIELD_REF(volatile u8, prim, 0xCu) = 0;
    FIELD_REF(volatile u8, prim, 0xDu) = 0;
    FIELD_REF(volatile u8, prim, 0xEu) = 0;
    FIELD_REF(volatile u8, prim, 0x14u) = 0;
    FIELD_REF(volatile u8, prim, 0x15u) = 0;
    FIELD_REF(volatile u8, prim, 0x16u) = 0;
    linkGridPrimitive(FIELD_REF(s32, D_1F800044, 0x34u),
                  FIELD_REF(s32, D_1F800044, 0x38u), 1, 0x1C);
    i++;
  } while (i < 8);
}
