#include "bof3/ui/shop00_internal.h"

/* @source 0x801D5D98
 * @behavior shop sub-step handler at table entry 0x12 of the sub-step handler
 *           table valuePanelSubstepTable (dispatched through dispatchUiSubTable1 with the UI
 *           sub-step byte D_80148652 as index): emits the shop panel strip
 *           through this EMI's panel strip emitter renderPanelStrip with the fixed
 *           panel arguments (0x14, 0x12, 0x118, 0x13) and the main-RAM
 *           CLUT-bank byte clutBank as the fifth argument, then clears the UI
 *           sub-step byte D_80148652. It then tests the overlay flag byte
 *           selectorRowState against 2 and the saved-state byte D_8014865C against
 *           the -2 sentinel: when either matches and the main-RAM byte
 *           panelExitGateState is set while the overlay byte panelConfirmGateState is clear, it
 *           clears the two halfword cells panelExitHighState/panelExitLowState and the
 *           work-block byte chargeArmedState, arms the sub-step byte D_80148652 with
 *           0x14 (the following table entry) and plays the main-exe cue 0xD0
 *           through the cue dispatcher playMainCue; when either matches
 *           otherwise it resets the frame timer phaseTimer and advances the UI
 *           phase byte D_80148651 by one. When neither gate byte matches it
 *           restarts the sequence at phase byte 1 with sub-step 1.
 * @status exact
 * @match 100.00
 * @residual none
 */
void confirmPanelExitStep(void) {
  u8* subStep;

  /* The original materializes the sub-step address once and reuses that base
   * for the clear, the 0x14 arm and the restart store (lui+addiu / sb through
   * one register that is not live across a call). */
  renderPanelStrip(0x14, 0x12, 0x118, 0x13, clutBank);
  subStep = &D_80148652;
  *subStep = 0;
  if (selectorRowState == 2 || D_8014865C == -2) {
    if (panelExitGateState != 0 && panelConfirmGateState == 0) {
      panelExitHighState = 0;
      panelExitLowState = 0;
      chargeArmedState = 0;
      *subStep = 0x14;
      playMainCue(0xD0);
    } else {
      phaseTimer = 0;
      D_80148651 = D_80148651 + 1;
    }
  } else {
    D_80148651 = 1;
    *subStep = 1;
  }
}
