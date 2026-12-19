#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x801DBFC8
 * @behavior Draw the fixed icon row at y 156, configured sprite 2 at 128, 91, and sprite
 * 0x0C followed by indexed run 67 at 8, 148. If GAME_FRONT_PAD_STATE is nonzero, clear
 * work byte 6 and advance byte 3. Always step the pair sequence and append the
 * dim tile.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderFixedIconInput(void) {
  WORLD00_AREA030_DRAW_PANEL_ROW(156);
  renderSpriteOptionalIndexed(8, 148, 67);
  if (GAME_FRONT_PAD_STATE != 0) {
    scratchpadWorkPointer[6] = 0;
    scratchpadWorkPointer[3]++;
  }
  advanceFrontWorkSequence();
  appendDimTile();
}
