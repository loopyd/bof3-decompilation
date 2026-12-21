#include "bof3/bof3.h"

/* Pointer cell of the work record this overlay publishes and every record
 * handler of the target reads. This body takes the record's draw pair from the
 * words at +0x34 and +0x38 and reads work byte 6 to select the shade triple of
 * the line.
 * @source 0x1F800044 @kind bss
 */
extern u8* D_1F800044;

/* Shared primitive cursor of the main executable: the draw-mode packet, the
 * flat line and the beam pair of this body are seeded in it.
 * @source 0x8014598C @kind unknown
 */
extern u8* g_PrimCursor;

/* Shade triple of the overlay drawing table this payload carries at
 * 0x801F442C: three consecutive bytes per shade row, selected by work byte 6
 * times three, of which 0x801F442C is the red member, 0x801F442D the green and
 * 0x801F442E the blue. This body shades the flat line it links between the two
 * record points.
 * @source 0x801F442C @kind data
 */
extern u8 shadeTripleTable[];
/* @source 0x801F442D @kind data */
extern u8 D_801F442D[];
/* @source 0x801F442E @kind data */
extern u8 D_801F442E[];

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

/* Gouraud beam emitter of this payload at 0x801F36DC: it takes the two screen
 * pairs this body hands it as the near end of each quad together with their
 * half widths and phases. The call passes the packet halfwords through the
 * default argument promotions, as the original call does. */
void renderBeamBetweenWidths();

/* One 8-byte projected screen entry: func_801AFFD8 writes the size pair the
 * caller seeds at +0x00/+0x02 and the converted extent halfword at +0x00 of its
 * output entry. The entries this body does not seed stay unwritten. */
typedef struct World03Area13913ScreenPair {
  u16 x;
  u16 y;
  u16 unk_04;
  u16 unk_06;
} World03Area13913ScreenPair;

/* @source 0x801F3288
 * @behavior Tinted pair connector of this overlay, called with the two
 *           three-word record points at +0x0C and +0x18 as its arguments. It
 *           seeds the draw mode with GetTPage(0, 1, 0x3C0, 0), links a 0xC-byte
 *           draw-mode packet through linkGridPrimitive with the record draw pair
 *           +0x34/+0x38 as the position words and size class 1, seeds the
 *           projection scratch through 0x801AFE18, and stamps the shared cursor
 *           through 0x8017AA80 as a flat line packet with semi-transparency
 *           cleared. Both points are projected into the packet's two vertex
 *           pairs through 0x801AFF04, the red, green and blue bytes come from
 *           the three bytes work byte 6 times three selects in the 0x801F442C
 *           shade run, and the line is appended with size 0x10 through
 *           linkGridPrimitive. It then takes the heading of the packet's own vertex
 *           delta through 0x8017A138, converts the fixed size pair {0x40, 0} at
 *           each point through 0x801AFFD8 to get that end's screen radius plus
 *           the frame-parity bit of 0x80143E6C, and hands both centres, both
 *           radii and the shared heading phased a quarter turn and three
 *           quarter turns to the beam emitter at 0x801F36DC. Finally it seeds
 *           the draw mode again with the same page and clears the semi-transp
 *           bit, then links a 0xC-byte draw-mode packet with the same record
 *           draw pair. Takes two point addresses and returns nothing; its
 *           0x68-byte frame keeps the 0x20-byte projection scratch at +0x30,
 *           the fixed size pair at +0x20, the converted pair at +0x28 and $ra
 *           with $s3..$s0 at +0x60..+0x50.
 *
 *           Shape evidence: a little-endian word compare of this 0x27C-byte
 *           span against the payloads under out/binaries finds the same body
 *           minus its trailing draw-mode restore at 0x801F2E10 of
 *           World04/Area168/13 (which calls its own beam emitter at 0x801F3040
 *           instead) and at 0x801F4798 of World03/Area148/13, whose exact lift
 *           renderLineQuadsBetween supplied the statement order, the
 *           pointer-local spelling and the reload points of the projection and
 *           conversion block; the spans differ in their draw-pair word offsets,
 *           shade run addresses, linked packet sizes and tails, so clone was
 *           declined.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderLineQuadsBetween(
    u8* point0, u8* point1) {
  World03Area13913ScreenPair size;
  World03Area13913ScreenPair converted;
  u8 scratch[0x20];
  LINE_F2* prim;
  s16 amp0;
  s16 amp1;
  s32 angle;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(0, 1, 0x3C0, 0), 0);
  linkGridPrimitive(FIELD_REF(s32, D_1F800044, 0x34u),
                FIELD_REF(s32, D_1F800044, 0x38u), 1, 0xC);
  func_801AFE18(scratch);
  prim = (LINE_F2*)g_PrimCursor;
  func_8017AA80(prim);
  SetSemiTrans(prim, 0);
  func_801AFF04(point0, &prim->x0);
  func_801AFF04(point1, &prim->x1);
  prim->r0 = shadeTripleTable[D_1F800044[6] * 3];
  prim->g0 = D_801F442D[D_1F800044[6] * 3];
  prim->b0 = D_801F442E[D_1F800044[6] * 3];
  linkGridPrimitive(FIELD_REF(s32, D_1F800044, 0x34u),
                FIELD_REF(s32, D_1F800044, 0x38u), 1, 0x10);
  angle = func_8017A138(prim->y1 - prim->y0, prim->x1 - prim->x0);
  size.x = 0x40;
  size.y = 0;
  func_801AFFD8(point0, &size, &converted);
  amp0 = converted.x + (D_80143E6C & 1);
  func_801AFFD8(point1, &size, &converted);
  amp1 = converted.x + (D_80143E6C & 1);
  renderBeamBetweenWidths(prim->x0, prim->y0, amp0, (u16)(angle + 0x400),
                          prim->x1, prim->y1, amp1, (u16)(angle + 0xC00));
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, GetTPage(0, 1, 0x3C0, 0), 0);
  linkGridPrimitive(FIELD_REF(s32, D_1F800044, 0x34u),
                FIELD_REF(s32, D_1F800044, 0x38u), 1, 0xC);
}
