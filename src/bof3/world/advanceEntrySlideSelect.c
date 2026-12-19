#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x801DC248
 * @behavior AREA030 panel step: increments slide byte 9 of the work record
 * published at the scratchpad cursor 0x1F800044, submits the panel pair at
 * (-80 * slide, 78), configures the sprite at 128 + 48 * slide at y 91 with the packed selector from
 * byte 6 of the active 0x98-byte work record workRecordTable[activeRecordIndexState],
 * draws that record byte together with the record byte at +0x90 through
 * renderSlidingAmountSummary, draws the icon row at (176, 156 + 30 * slide) and, while the
 * dispatch byte 0xB reads 1 or 2, sprite 0x0C at (8, 148 + 30 * slide) with indexed run 68
 * (dispatch 1) or 66 (dispatch 2) through renderSpriteOptionalIndexed. Once the slide count
 * reaches 4 it clears byte 9 and selects the next work state: dispatch 1 with a
 * clear flag byte 6 selects state 11, every other case selects state 1, and
 * both paths clear the dispatch byte, where the second also advances the
 * front-end step counter frontendStepState. Both paths then start the front-end
 * selection effect and queue sound cue 0x203. The step ends with
 * advanceFrontWorkSequence.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceEntrySlideSelect(void) {
  u8* work;
  u8* state;
  u8* step_byte;

  scratchpadWorkPointer[9]++;
  submitPanelPair((s16)(scratchpadWorkPointer[9] * -80), 78);
  configureSpriteClut((s16)(128 + scratchpadWorkPointer[9] * 48), 91,
                      workRecordTable[activeRecordIndexState].unk_02[4]);
  renderSlidingAmountSummary(workRecordTable[activeRecordIndexState].unk_02[4],
                workRecordTable[activeRecordIndexState].unk_90[0], scratchpadWorkPointer[9]);
  renderSummaryThresholdIcons(176, (s16)(scratchpadWorkPointer[9] * 30 + 156));
  work = scratchpadWorkPointer;
  if (work[0xB] == 1) {
    renderSpriteOptionalIndexed(8, work[9] * 30 + 148, 68);
  } else if (work[0xB] == 2) {
    renderSpriteOptionalIndexed(8, work[9] * 30 + 148, 66);
  }
  state = scratchpadWorkPointer;
  if (state[9] == 4) {
    state[9] = 0;
    state = scratchpadWorkPointer;
    if (state[0xB] == 1 && state[6] == 0) {
      state[2] = 0x0B;
      scratchpadWorkPointer[3] = 0;
    } else {
      work = scratchpadWorkPointer;
      work[2] = 1;
      scratchpadWorkPointer[3] = 0;
      step_byte = &frontendStepState;
      *step_byte = *step_byte + 1;
    }
    func_8015D404(0, 1);
    activateFrontendSelection(0x28, 0x64, 8);
    queueFrontendCue(0x203);
  }
  advanceFrontWorkSequence();
}
