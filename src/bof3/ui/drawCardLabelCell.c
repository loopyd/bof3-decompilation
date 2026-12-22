#include "bof3/bof3.h"

/* Graphics-type query of the running executable. */
extern s32 GetGraphType(void); /* @source 0x8017B2B4 */

/* Primitive append helper of the resident executable. */
extern void appendRenderPrim(s32 ot_index,
                             s32 packet_size); /* @source 0x8014E5A0 */

/* Shared primitive cursor the overlay emitters draw through. */
extern u8 *g_PrimCursor; /* @source 0x8014598C @kind bss */

/* Shaded-rectangle filler of the resident executable. */
/* @source 0x801AE3F0 @kind function */
extern void drawFramedTexturedPanel(u16 x, u16 y, u32 width, u32 height, u32 shade,
                          u32 clut);

/* Text submitter of the resident executable. */
/* @source 0x8014F800 @kind function */
extern void drawEncodedTextAt(s32 x, s32 y, s32 arg2, u32 arg3,
                          u32 arg4);

/* Sprite-sheet blitter of this overlay, at 0x801D2EDC. */
extern void renderOpaqueSpriteSheet(s16 x, s16 y, u8 sprite);

/* Shared clut byte of the panels the resident executable paints. */
extern u8 clutBank; /* @source 0x80144952 @kind data */

/* Three four-byte label cells: HIGH, LOW and SET. */
extern u8 D_801DAC54[][4]; /* @source 0x801DAC54 @kind table */

/* @source 0x801D2AC4
 * @behavior Draws one card cell of the card state row: paints its 0x2A by
 *           0x14 backing rectangle at (x, y) through drawFramedTexturedPanel with shade
 *           zero and the main-RAM clut byte 0x80144952, installs a draw mode
 *           at g_PrimCursor whose texture page is 0x2D when the first
 *           GetGraphType query answers 1 or the second answers 2 and 0x1D
 *           otherwise, and appends that 0xC-byte packet at ordering-table slot
 *           1. Glyph 0 then blits sheet sprite 0xA, glyph 1 sprite 9 and glyph
 *           2 sprite 0xA through renderOpaqueSpriteSheet at (x, y), and each
 *           submits the four-byte label cell D_801DAC54[label] through
 *           drawEncodedTextAt at x plus 0xA when label is nonzero and x plus 6
 *           when it is zero, at y plus 3; glyph 0 passes mask 4 and glyphs 1
 *           and 2 mask 3 while only glyph 2 passes colour 7. Any other glyph
 *           draws nothing beyond the backing rectangle and draw mode. Nothing
 *           is returned.
 * @status partial
 * @match 87.23
 * @residual 123 of 141 instructions match at 540 of 564 bytes. The backing
 *           rectangle, draw mode, sprite blit and common text call agree; each
 *           of the three glyph arms is two instructions short because the
 *           label offset ternary is if-converted into a conditional add where
 *           the original keeps a two-armed plus-6 or plus-10 branch with two
 *           separate sign-extension shifts and a shared arithmetic shift.
 */
void drawCardLabelCell(s16 x, s16 y, u8 label, u8 glyph) {
  s32 page;

  drawFramedTexturedPanel((u16)x, (u16)y, 0x2A, 0x14, 0, clutBank);

  if (GetGraphType() == 1) {
    page = 0x2D;
  } else if (GetGraphType() == 2) {
    page = 0x2D;
  } else {
    page = 0x1D;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0, page, 0);
  appendRenderPrim(1, 0xC);

  switch (glyph) {
  case 0:
    renderOpaqueSpriteSheet((s16)x, (s16)y, 0xA);
    drawEncodedTextAt((s16)((s16)x + (label == 0 ? 6 : 10)), (s16)(y + 3), 0, 4,
                  (u32)D_801DAC54[label]);
    break;
  case 1:
    renderOpaqueSpriteSheet((s16)x, (s16)y, 9);
    drawEncodedTextAt((s16)((s16)x + (label == 0 ? 6 : 10)), (s16)(y + 3), 0, 3,
                  (u32)D_801DAC54[label]);
    break;
  case 2:
    renderOpaqueSpriteSheet((s16)x, (s16)y, 0xA);
    drawEncodedTextAt((s16)((s16)x + (label == 0 ? 6 : 10)), (s16)(y + 3), 7, 3,
                  (u32)D_801DAC54[label]);
    break;
  }
}
