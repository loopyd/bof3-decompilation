#include "bof3/ui/shop00_internal.h"

/* @source 0x801D4A3C
 * @behavior shop sub-step handler at table entry 4 of the sub-step handler
 *           table valuePanelSubstepTable, which dispatchUiSubTable1 dispatches with the UI
 *           sub-step byte D_80148652 as index: emits the shop panel strip
 *           through this EMI's panel strip emitter renderPanelStrip with the fixed
 *           panel arguments (0x14, 0x12, 0x118, 0x13) and the main-RAM
 *           CLUT-bank byte clutBank as the fifth argument, submits the
 *           texture row 0x1C at row 0x16 through drawEncodedTextAt with the value
 *           returned by resolveTextHandle(0x98) as its fifth argument, and draws
 *           the sliding shop value panel through the value-panel emitter
 *           drawShopValuePanel at the origin (0x62, 0x4C) with the overlay flag byte
 *           valuePanelVariantState, the low byte D_8018E260 of the selection and the variant
 *           constant 1.
 *           While the pad state GAME_FRONT_PAD_STATE carries one of the vertical
 *           direction bits 0x5000 it cycles shopValueSelectionState between
 *           the bytes D_801E6088 and D_801E608C armed by armShopValueSubstep.
 *           It calls queueFrontendCue with 0x101 if the new selection differs
 *           from the low byte of the previous selection. While the pad state shares a bit
 *           with the confirm mask confirmPadMaskState it arms the transition variant
 *           byte panelVariantState with 0x19, sets the sub-step byte to 0x13 (the
 *           panel transition handler func_801D5E88, which switches on that
 *           variant byte), re-arms the frame timer phaseTimer with 2, archives
 *           the sub-step value it read incremented by one into archivedSubstepState and
 *           plays the accept cue 0x104. While the pad state shares a bit with
 *           the cancel mask padCancelMaskState it plays the cancel cue 0x106, sets the
 *           overlay byte panelCancelFlagState and arms the sub-step byte with 6.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderToggleAcceptCancel(void) {
  u8 previousSelection;
  u8 previous;
  u8* step;
  u16* pad;

  renderPanelStrip(0x14, 0x12, 0x118, 0x13, clutBank);
  drawEncodedTextAt(0x1C, 0x16, 0, 0xFF, resolveTextHandle(0x98));
  drawShopValuePanel(0x62, 0x4C, valuePanelVariantState, D_8018E260, 1);
  previousSelection = shopValueSelectionState;
  if (GAME_FRONT_PAD_STATE & 0x5000) {
    if (shopValueSelectionState == D_801E6088) {
      shopValueSelectionState = D_801E608C;
    } else {
      shopValueSelectionState = D_801E6088;
    }
    if (previousSelection != shopValueSelectionState) {
      queueFrontendCue(0x101);
    }
  }
  pad = &GAME_FRONT_PAD_STATE;
  if (*pad & confirmPadMaskState) {
    panelVariantState = 0x19;
    step = &D_80148652;
    previous = *step;
    *step = 0x13;
    phaseTimer = 2;
    archivedSubstepState = previous + 1;
    queueFrontendCue(0x104);
  }
  if (*pad & padCancelMaskState) {
    queueFrontendCue(0x106);
    panelCancelFlagState = 1;
    D_80148652 = 6;
  }
}
