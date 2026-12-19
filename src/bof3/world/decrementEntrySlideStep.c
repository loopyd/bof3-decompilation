#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x801DB808
 * @behavior Decrement work byte 9 modulo 256 and draw the panel pair and configured
 * sprite 2 at 128, 91. Draw the selected entry with amount zero and the fresh
 * countdown as its third, sliding-position argument. A fresh zero read
 * advances byte 3. Always step the pair sequence and append the dim tile.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementEntrySlideStep(void) {
  u8* work;

  work = scratchpadWorkPointer;
  work[9] = work[9] - 1;
  submitPanelPair(0, 78);
  configureSpriteClut(0x80, 91, workRecordTable[activeRecordIndexState].unk_02[4]);
  renderSlidingAmountSummary(workRecordTable[activeRecordIndexState].unk_02[4], 0, scratchpadWorkPointer[9]);
  work = scratchpadWorkPointer;
  if (work[9] == 0) {
    work[3]++;
  }
  advanceFrontWorkSequence();
  appendDimTile();
}
