#include "bof3/bof3.h"

/* Shaded-box filler of the resident executable. */
/* @source 0x801AE3F0 @kind function */
extern void drawFramedTexturedPanel(u16 x, u16 y, u32 width, u32 height, u32 shade,
                          u32 clut);

/* Text submitter of the resident executable. */
/* @source 0x8014F800 @kind function */
extern void drawEncodedTextAt(s16 arg0, s16 arg1, s32 arg2, u32 arg3,
                          u32 arg4);

/* Primitive append helper of the resident executable. */
extern void appendRenderPrim(s32 ot_index,
                             s32 packet_size); /* @source 0x8014E5A0 */

/* Shared primitive cursor the overlay emitters draw through. */
extern u8 *g_PrimCursor; /* @source 0x8014598C @kind bss */

/* Shared clut byte of the panel the resident executable paints. */
extern u8 clutBank; /* @source 0x80144952 @kind data */

/* Card-id work run of this overlay. */
extern u8 D_801DB080[]; /* @source 0x801DB080 @kind data */

/* The four colour-channel bytes of each of the sixty stride-9 records that
 * start at 0x801F2705. */
extern u8 slotRedWeightTable[]; /* @source 0x801F2705 @kind data */
extern u8 slotGreenChannelTable[]; /* @source 0x801F2706 @kind data */
extern u8 D_801F2707[]; /* @source 0x801F2707 @kind data */
extern u8 slotCyanChannelTable[]; /* @source 0x801F2708 @kind data */

extern void drawSmallWindowFrame(s16 x, s16 y);
extern void drawGradientBar(s16 x, s16 y, s32 width, u8 channel);

/* @source 0x801D830C
 * @behavior Draws the record stat panel at the top-left corner (x, y): it
 *           fills the 0x48 by 0x26 shaded box with shade 0x80 and the shared
 *           clut byte 0x80144952, draws the small window frame at (x, y),
 *           stamps a 0x3C by 0x10 tile at the shared primitive cursor from the
 *           5-byte-stride name row 0x801457E8 that slot selects or from the
 *           work run at 0x801DB080 when flag is nonzero, positioned at (x + 6,
 *           y + 0x12) and appended at ordering-table slot 1 with size 0x10. It
 *           submits the name text at (x + 6, y + 4) with mask 5 and then draws
 *           four gradient bars at (x + 6, y + 0x12), (x + 6, y + 0x16),
 *           (x + 6, y + 0x1A) and (x + 6, y + 0x1E), one per channel 0 through
 *           3, each as wide as twelve times the slot's stride-9 channel byte at
 *           0x801F2705, 0x801F2706, 0x801F2707 and 0x801F2708. Nothing is
 *           returned.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRecordStatPanel(s16 x, s16 y, u8 slot, u8 flag) {
  TILE *prim;
  u8 *block;
  u8 *names;
  u32 offset;

  block = &clutBank;
  drawFramedTexturedPanel((u16)x, (u16)y, 0x48, 0x26, 0x80, block[0]);
  drawSmallWindowFrame(x, y);
  if ((flag & 0xFF) == 0) {
    offset = slot * 5;
    names = block + 0xE96;
    drawEncodedTextAt((s16)(x + 6), (s16)(y + 4), 0, 5, (u32)&names[offset]);
  } else {
    drawEncodedTextAt((s16)(x + 6), (s16)(y + 4), 0, 5, (u32)D_801DB080);
  }
  prim = (TILE *)g_PrimCursor;
  SetTile(prim);
  prim->x0 = x + 6;
  prim->y0 = y + 0x12;
  prim->w = 0x3C;
  prim->h = 0x10;
  prim->r0 = 0;
  prim->g0 = 0;
  prim->b0 = 0;
  appendRenderPrim(1, 0x10);
  drawGradientBar((s16)(x + 6), (s16)(y + 0x12),
                  slotRedWeightTable[slot * 9] * 12, 0);
  drawGradientBar((s16)(x + 6), (s16)(y + 0x16),
                  slotGreenChannelTable[slot * 9] * 12, 1);
  drawGradientBar((s16)(x + 6), (s16)(y + 0x1A),
                  D_801F2707[slot * 9] * 12, 2);
  drawGradientBar((s16)(x + 6), (s16)(y + 0x1E),
                  slotCyanChannelTable[slot * 9] * 12, 3);
}
