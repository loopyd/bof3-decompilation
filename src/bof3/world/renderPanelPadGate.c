#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x801DBEDC
 * @behavior Draw the entry panel row, configured sprite 2 at 128, 91, and sprite 0x0C
 * followed by indexed run 66 at 8, 148. A nonzero 0x50 input mask selects
 * handler byte 3 = 14. Always step the pair sequence and append the dim tile.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderPanelPadGate(void) {
  WORLD00_AREA030_DRAW_PANEL_ROW(156);
  renderSpriteOptionalIndexed(8, 148, 66);
  if ((GAME_FRONT_PAD_STATE & 0x50) != 0) {
    /* The fixed-address scratch cursor view, not the named scratchpadWorkPointer symbol:
     * only this representation reproduces the original's constant-in-delay-slot
     * store schedule (li v0,14 before the cursor load). */
    WORLD00_AREA030_SCRATCH_PTR[3] = 0x0E;
  }
  advanceFrontWorkSequence();
  appendDimTile();
}
