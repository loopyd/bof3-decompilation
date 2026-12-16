#include "bof3/bof3.h"

/* Graphics-type query of the running executable. */
extern s32 GetGraphType(void); /* @source 0x8017B2B4 */

/* Primitive append helper of the resident executable. */
extern void appendRenderPrim(s32 ot_index,
                             s32 packet_size); /* @source 0x8014E5A0 */

/* Shared primitive cursor the overlay emitters draw through. */
extern u8 *g_PrimCursor; /* @source 0x8014598C @kind bss */

/* Sprite-sheet blitter of this overlay, at 0x801D2EDC. */
extern void renderOpaqueSpriteSheet(s16 x, s16 y, u8 sprite);

/* @source 0x801D2FA4
 * @behavior Draws the decorative sprite backdrop of a card panel: it first
 *           installs a draw mode at g_PrimCursor whose texture page is 0x2D
 *           when the first GetGraphType query answers 1 or the second answers
 *           2 and 0x1D otherwise, and appends that 0xC-byte packet at
 *           ordering-table slot 1. It then blits the panel pieces through
 *           renderOpaqueSpriteSheet: sprite 0 at (x, y), sprite 1 six times at
 *           x plus 0x20 in steps of 8, sprite 2 at x plus 0x50, sprite 3 at x
 *           plus 0x68, sprites 4 and 5 at x and x plus 0x68 for the two rows y
 *           plus 0x18 in steps of 6, sprite 6 at (x, y plus 0x23), sprite 7
 *           twelve times at y plus 0x23 starting at x plus 8 in steps of 8,
 *           and sprite 8 at (x plus 0x68, y plus 0x23). Nothing is returned.
 * @status exact
 * @match 100.00
 * @residual none
 */
void drawCardPanelBackdrop(s16 x, s16 y) {
  s32 i;
  s32 page;

  if (GetGraphType() == 1) {
    page = 0x2D;
  } else if (GetGraphType() == 2) {
    page = 0x2D;
  } else {
    page = 0x1D;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0, page, 0);
  appendRenderPrim(1, 0xC);

  renderOpaqueSpriteSheet((s16)x, (s16)y, 0);
  for (i = 0; i < 6; i++) {
    renderOpaqueSpriteSheet((s16)(x + 0x20 + i * 8), (s16)y, 1);
  }
  renderOpaqueSpriteSheet((s16)(x + 0x50), (s16)y, 2);
  renderOpaqueSpriteSheet((s16)(x + 0x68), (s16)y, 3);
  for (i = 0; i < 2; i++) {
    renderOpaqueSpriteSheet((s16)x, (s16)(y + 0x18 + i * 6), 4);
    renderOpaqueSpriteSheet((s16)(x + 0x68), (s16)(y + 0x18 + i * 6), 5);
  }
  renderOpaqueSpriteSheet((s16)x, (s16)(y + 0x23), 6);
  for (i = 0; i < 12; i++) {
    renderOpaqueSpriteSheet((s16)(x + 8 + i * 8), (s16)(y + 0x23), 7);
  }
  renderOpaqueSpriteSheet((s16)(x + 0x68), (s16)(y + 0x23), 8);
}
