#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x801DB620
 * @behavior Decrement work byte 9 and draw the panel pair at horizontal offset -40 *
 * count, y 78. At zero, request cue 0x20C or 0x20B according to the selected
 * record's byte 0x1D, reload countdown 4 and advance byte 3. Always step the
 * pair sequence and append the dim tile.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementPanelSlideReload(void) {
  u8* slideWork;
  u32 recordIndex;
  u32 cue;

  slideWork = scratchpadWorkPointer;
  slideWork[9] = slideWork[9] - 1;
  submitPanelPair((s16)(-40 * scratchpadWorkPointer[9]), 78);
  if (scratchpadWorkPointer[9] == 0) {
    recordIndex = workRecordTable[activeRecordIndexState].unk_02[4];
    if (areaScaleRecordTable[recordIndex].unk_1C[1] > 1) {
      cue = 0x20C;
    } else {
      cue = 0x20B;
    }
    queueFrontendCue((u16)cue);
    scratchpadWorkPointer[9] = 4;
    slideWork = scratchpadWorkPointer;
    slideWork[3]++;
  }
  advanceFrontWorkSequence();
  appendDimTile();
}
