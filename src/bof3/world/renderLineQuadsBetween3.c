#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell published by the front end and bound by
 * this target's map. This body re-materialises the cell and reloads the
 * published pointer before each of the three shade-byte lookups, because the
 * colour stores between them may alias the cell.
 * @source 0x1F800044 @kind data
 */
extern u8* scratchpadWorkPointer;

/* Shared primitive cursor of the main executable: the draw-mode packet, the
 * flat line and the beam pair of this body are seeded in it.
 * @source 0x8014598C @kind unknown
 */
extern u8* g_PrimCursor;

/* Shade triple run of this payload's textbin tail at 0x801F4B2C: three
 * consecutive bytes per shade row, selected by work byte 6 times three, of
 * which 0x801F4B2C is the red member (the map-named shadeTripleTable),
 * 0x801F4B2D the green and 0x801F4B2E the blue. This body shades the flat line
 * it links between the two record points.
 * @source 0x801F4B2C @kind data
 */
extern u8 shadeTripleTable[];
/* @source 0x801F4B2D @kind data */
extern u8 D_801F4B2D[];
/* @source 0x801F4B2E @kind data */
extern u8 D_801F4B2E[];

/* Shared per-frame counter whose low bit the two extent conversions of this
 * body add to the converted amplitude. */
extern u32 D_80143E6C; /* @source 0x80143E6C @kind data */

/* Shared services of the main executable, outside this overlay's payload. */
extern void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */
extern void func_801AFE18(void* arg0);
extern void func_8017AA80(void* arg0);
extern void func_801AFF04(const void* arg0, void* arg1);
extern void func_801AFFD8(const void* arg0, const void* arg1, void* arg2);
extern s32 func_8017A138(s32 arg0, s32 arg1);

/* Gouraud beam emitter of this payload at 0x801F3040, lifted as
 * renderBeamBetweenWidths.c: it takes the two screen pairs as the near end of
 * each of its two quads together with their signed half widths and unsigned
 * phases. The call passes the packet halfwords through the default argument
 * promotions, as the original call does. */
void renderBeamBetweenWidths();

/* One 8-byte projected screen entry: func_801AFFD8 writes the size pair the
 * caller seeds at +0x00/+0x02 and the converted extent halfword at +0x00 of
 * its output entry. The entries this body does not seed stay unwritten. */
typedef struct World04Area16813ScreenPair {
  u16 x;
  u16 y;
  u16 unk_04;
  u16 unk_06;
} World04Area16813ScreenPair;

/* @source 0x801F2E10
 * @behavior Flat-line and beam connector of this overlay, called with the two
 *           three-word work record points at +0x0C and +0x18 as its arguments.
 *           It seeds the draw mode with GetTPage(0, 1, 0x3C0, 0) on the shared
 *           primitive cursor, links a 0xC-byte draw-mode packet through
 *           linkGridPrimitive with the record position pair at +0x0C and +0x10 as
 *           the two position words and kind 1, fills the 0x20-byte projection
 *           scratch through 0x801AFE18, and stamps the shared cursor through
 *           0x8017AA80 as a flat line packet with semi-transparency cleared.
 *           Both points are projected into the packet's two vertex pairs
 *           through 0x801AFF04, the red, green and blue bytes come from the
 *           three bytes work byte 6 times three selects in the 0x801F4B2C
 *           shade run, and the line is linked with size 0x10 through
 *           linkGridPrimitive with the same record position pair. It then takes
 *           the heading of the packet's own vertex delta through 0x8017A138,
 *           converts the fixed size pair {0x40, 0} at each point through
 *           0x801AFFD8 to get that end's screen extent plus the frame-parity
 *           bit of 0x80143E6C, and hands both centres, both extents and the
 *           shared heading phased a quarter turn and three quarter turns to
 *           the beam emitter at 0x801F3040. Takes two point addresses and
 *           returns nothing; its 0x68-byte frame keeps the 0x20-byte
 *           projection scratch at +0x30, the fixed size pair at +0x20, the
 *           converted pair at +0x28 and $ra with $s3..$s0 at +0x60..+0x50.
 *
 *           Shape and name evidence: a little-endian word compare of this
 *           0x230-byte span against World03/Area139/13's renderLineQuadsBetween
 *           at 0x801F3288 finds the same body without that body's trailing
 *           draw-mode restore; the sixteen differing words are the two
 *           draw-pair load offsets (0xC/0x10 here, 0x34/0x38 there), the three
 *           shade-run low words, the beam-emitter call target and the shorter
 *           tail, so clone was declined and that exact lift supplied the
 *           statement order, the pointer-local spelling and the reload points.
 *           This span's only in-image reference is the jal at 0x801F2D60
 *           inside seedFlaggedStepFields (0x801F2CE0), which passes the work
 *           record addresses +0x0C and +0x18 into this entry.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderLineQuadsBetween(
    u8* point0, u8* point1) {
  World04Area16813ScreenPair size;
  World04Area16813ScreenPair converted;
  u8 scratch[0x20];
  LINE_F2* prim;
  s16 amp0;
  s16 amp1;
  s32 angle;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(0, 1, 0x3C0, 0), 0);
  linkGridPrimitive(FIELD_REF(s32, scratchpadWorkPointer, 0xCu),
                FIELD_REF(s32, scratchpadWorkPointer, 0x10u), 1, 0xC);
  func_801AFE18(scratch);
  prim = (LINE_F2*)g_PrimCursor;
  func_8017AA80(prim);
  SetSemiTrans(prim, 0);
  func_801AFF04(point0, &prim->x0);
  func_801AFF04(point1, &prim->x1);
  prim->r0 = shadeTripleTable[scratchpadWorkPointer[6] * 3];
  prim->g0 = D_801F4B2D[scratchpadWorkPointer[6] * 3];
  prim->b0 = D_801F4B2E[scratchpadWorkPointer[6] * 3];
  linkGridPrimitive(FIELD_REF(s32, scratchpadWorkPointer, 0xCu),
                FIELD_REF(s32, scratchpadWorkPointer, 0x10u), 1, 0x10);
  angle = func_8017A138(prim->y1 - prim->y0, prim->x1 - prim->x0);
  size.x = 0x40;
  size.y = 0;
  func_801AFFD8(point0, &size, &converted);
  amp0 = converted.x + (D_80143E6C & 1);
  func_801AFFD8(point1, &size, &converted);
  amp1 = converted.x + (D_80143E6C & 1);
  renderBeamBetweenWidths(prim->x0, prim->y0, amp0, (u16)(angle + 0x400),
                          prim->x1, prim->y1, amp1, (u16)(angle + 0xC00));
}
