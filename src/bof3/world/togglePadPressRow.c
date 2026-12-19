#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x801DC0CC
 * @behavior AREA030 panel step: submits the panel pair at y 78, configures the
 * sprite at 0x80 at y 91 with the packed selector from byte 6 of the active 0x98-byte work record
 * workRecordTable[activeRecordIndexState], draws that record byte together with the record byte
 * at +0x90 through renderSlidingAmountSummary, draws the icon row at (176, 156) and sprite
 * 0x0C with indexed run 68 at (8, 148), then reacts to the shared pad word GAME_FRONT_PAD_STATE: while its
 * 0x5000 bits are set it plays cue 0x100 and inverts byte 6 of the scratch
 * work-record cursor at 0x1F800044; otherwise, while its 0x40 bit is set it
 * plays cue 0x103, and while its 0x10 bit is set it stores 1 in that byte and
 * plays cue 0x106; either of those arms then plays cue 0x102 and advances that
 * cursor dispatch byte 3. It then submits the row marker at (0x20, 0xB6 + 12 *
 * byte 6) through drawCursorMarker, runs advanceFrontWorkSequence and appends the dim tile.
 * @status exact
 * @match 100.00
 * @residual none
 */
void togglePadPressRow(void) {
  WORLD00_AREA030_DRAW_PANEL_ROW(156);
  renderSpriteOptionalIndexed(8, 148, 68);
  if ((GAME_FRONT_PAD_STATE & 0x5000) != 0) {
    queueFrontendCue(0x100);
    scratchpadWorkPointer[6] ^= 1;
  } else if ((GAME_FRONT_PAD_STATE & 0x40) != 0) {
    queueFrontendCue(0x103);
    queueFrontendCue(0x102);
    scratchpadWorkPointer[3]++;
  } else if ((GAME_FRONT_PAD_STATE & 0x10) != 0) {
    scratchpadWorkPointer[6] = 1;
    queueFrontendCue(0x106);
    queueFrontendCue(0x102);
    scratchpadWorkPointer[3]++;
  }
  drawCursorMarker(0x20, scratchpadWorkPointer[6] * 12 + 0xB6, 0);
  advanceFrontWorkSequence();
  appendDimTile();
}
