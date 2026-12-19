#include "bof3/ui/shop00_internal.h"

/* Main-executable sprite emitter at 0x801AF2A0, which fills one GT quad from
 * the sprite-record table entry the id selects and appends it at slot 1 as
 * 0x14 bytes; the id selects one of the border pieces 0x28 through 0x2F.
 * @source 0x801AF2A0 */
extern void func_801AF2A0(s16 x, s16 y, u8 sprite_id, u8 flags);

/* @source 0x801DD350
 * @behavior Panel frame of the shop overlay: takes the frame origin and the two
 *           cell counts of the grid it encloses, installs the texture page
 *           GetTPage(0, 0, 0x380, 0x100) as the draw-mode packet at g_PrimCursor
 *           with dfe 0, dtd 0 and no texture window appended at slot 1 as 0xC
 *           bytes, and then draws the border of an 8-pixel cell grid as eight
 *           border-piece sprites at slot 1: for every column below the column
 *           count it draws the top piece 0x29 at x plus (column + 1) * 8 and y
 *           and the bottom piece 0x2E at the same x and y plus (height + 1) * 8.
 *           For every row below the row count it draws the left piece 0x2B at
 *           x and the row y and the right piece 0x2C at x plus (width + 1) * 8
 *           and the same row y. The four corners close the frame in the order
 *           0x28 at (x, y), 0x2A at the right x and y, 0x2D at x and the bottom
 *           y and 0x2F at the right x and the bottom y. Both counts are read as
 *           bytes, so a zero count skips that edge walk while the four corners
 *           are always drawn. The 552 bytes equal the SHISU renderPanelFrame
 *           body and the BATE renderPanelFrame2 body word for word.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderPanelFrame(s16 x, s16 y, u8 w, u8 h) {
  u8 i;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, GetTPage(0, 0, 0x380, 0x100), 0);
  GpuAppendPrim(1, 0xC);

  for (i = 0; i < w; i++) {
    func_801AF2A0(x + (i + 1) * 8, y, 0x29, 0);
    func_801AF2A0(x + (i + 1) * 8, y + (h + 1) * 8, 0x2E, 0);
  }

  for (i = 0; i < h; i++) {
    func_801AF2A0(x, y + (i + 1) * 8, 0x2B, 0);
    func_801AF2A0(x + (w + 1) * 8, y + (i + 1) * 8, 0x2C, 0);
  }

  func_801AF2A0(x, y, 0x28, 0);
  func_801AF2A0(x + (w + 1) * 8, y, 0x2A, 0);
  func_801AF2A0(x, y + (h + 1) * 8, 0x2D, 0);
  func_801AF2A0(x + (w + 1) * 8, y + (h + 1) * 8, 0x2F, 0);
}
