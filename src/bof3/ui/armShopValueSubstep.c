#include "bof3/ui/shop00_internal.h"

/* @source 0x801D47AC
 * @behavior shop value-panel sub-step handler at table entry 2 of the sub-step
 *           handler table valuePanelSubstepTable, which dispatchUiSubTable1 dispatches with the
 *           UI sub-step byte D_80148652 as index: it emits the shop panel strip
 *           through this EMI's panel strip emitter renderPanelStrip with the fixed
 *           panel arguments (0x14, 0x12, 0x118, 0x13) and the main-RAM
 *           CLUT-bank byte clutBank as the fifth argument, submits the
 *           texture row 0x1C at row 0x16 through drawEncodedTextAt with the value
 *           returned by resolveTextHandle(panelVariantState + 0x85) as its fifth
 *           argument, and clears the panel through runEachOccupiedStep with five zero
 *           arguments twice, drawing the main-RAM value word D_8018E260 as 0
 *           before the first clear and as 1 before the second.
 *           The selected panel action id D_8018E228 is read before that second
 *           clear and again after it, and the two reads select which values the
 *           value panel offers: both reads apart from 0 and 2 play the main-exe
 *           sound cue 0x107 through the cue dispatcher queueFrontendCue, clear the
 *           value-panel variant byte valuePanelVariantState and arm the UI sub-step byte
 *           D_80148652 with 0xC instead. Every other combination arms the
 *           overlay-local pair of selectable values D_801E6088/D_801E608C with
 *           (0, 1) and the drawn value 0 for one read pair, with (0, 0) and the
 *           drawn value 0 for a first read of 0 or 2 followed by a second read
 *           outside that set, and with (1, 1) and the drawn value 1 for the
 *           reverse. Those paths arm the variant byte with 3, 1 and 2
 *           respectively and then re-arm the frame timer phaseTimer with 4 and
 *           advance the UI sub-step byte by one, which enters the value-panel
 *           slide-in step retreatValuePanelStep.
 * @status exact
 * @match 100.00
 * @residual none
 */
void armShopValueSubstep(void) {
  u32 armedActionId;
  u32 currentActionId;

  renderPanelStrip(0x14, 0x12, 0x118, 0x13, clutBank);
  drawEncodedTextAt(0x1C, 0x16, 0, 0xFF, resolveTextHandle(panelVariantState + 0x85));
  shopValueSelectionState = 0;
  runEachOccupiedStep(0, 0, 0, 0, 0);
  armedActionId = D_8018E228;
  shopValueSelectionState = 1;
  runEachOccupiedStep(0, 0, 0, 0, 0);
  currentActionId = D_8018E228;
  if (armedActionId == 0 || armedActionId == 2) {
    if (currentActionId == 0 || currentActionId == 2) {
      D_801E608C = 1;
      shopValueSelectionState = 0;
      D_801E6088 = 0;
      valuePanelVariantState = 3;
    } else {
      shopValueSelectionState = 0;
      D_801E6088 = 0;
      D_801E608C = 0;
      valuePanelVariantState = 1;
    }
  } else {
    if (currentActionId == 0 || currentActionId == 2) {
      D_801E6088 = 1;
      D_801E608C = 1;
      shopValueSelectionState = 1;
      valuePanelVariantState = 2;
    } else {
      queueFrontendCue(0x107);
      D_80148652 = 0xC;
      valuePanelVariantState = 0;
      return;
    }
  }
  phaseTimer = 4;
  D_80148652 = D_80148652 + 1;
}
