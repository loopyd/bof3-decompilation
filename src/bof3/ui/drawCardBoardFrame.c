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

/* @source 0x801D4910
 * @behavior Draws the 0x50 by 0x78 card board backdrop at (x, y). It first
 *           installs a draw mode at g_PrimCursor whose texture page is 0x2D
 *           when the first GetGraphType query answers 1 or the second answers
 *           2 and 0x1D otherwise, and appends that 0xC-byte packet at
 *           ordering-table slot 1. It then edges the board through
 *           renderOpaqueSpriteSheet: sprite 0xB at (x, y), sprite 0xD nine
 *           times along the top edge starting at x plus 8 on y minus 1,
 *           sprite 0xC at (x plus 0x4F, y), sprites 0xE and 0xF on the left
 *           and right edges at x and x plus 0x50 for fourteen rows starting at
 *           y plus 8 in steps of 8, sprite 0x10 at (x, y plus 0x78), sprite
 *           0xD nine times along the bottom edge starting at x plus 8 on y
 *           plus 0x78, and sprite 0x11 at (x plus 0x50, y plus 0x78). Nothing
 *           is returned.
 * @status exact
 * @match 100.00
 * @residual none
 */
void drawCardBoardFrame(s16 x, s16 y) {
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

  renderOpaqueSpriteSheet((s16)x, (s16)y, 0xB);
  for (i = 0; i < 9; i++) {
    renderOpaqueSpriteSheet((s16)(x + 8 + i * 8), (s16)(y - 1), 0xD);
  }
  renderOpaqueSpriteSheet((s16)(x + 0x4F), (s16)y, 0xC);
  for (i = 0; i < 14; i++) {
    renderOpaqueSpriteSheet((s16)x, (s16)(y + 8 + i * 8), 0xE);
    renderOpaqueSpriteSheet((s16)(x + 0x50), (s16)(y + 8 + i * 8), 0xF);
  }
  renderOpaqueSpriteSheet((s16)x, (s16)(y + 0x78), 0x10);
  for (i = 0; i < 9; i++) {
    renderOpaqueSpriteSheet((s16)(x + 8 + i * 8), (s16)(y + 0x78), 0xD);
  }
  renderOpaqueSpriteSheet((s16)(x + 0x50), (s16)(y + 0x78), 0x11);
}
