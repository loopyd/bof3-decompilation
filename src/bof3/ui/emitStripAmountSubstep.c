#include "bof3/ui/shop00_internal.h"

/* @source 0x801D3B98
 * @behavior shop UI sub-step handler reached as entry 1 of the sub-step table
 *           panelStripPhaseTable, which the dispatcher func_801D3AA8 selects with the UI
 *           sub-step byte D_80148652: it emits the shop panel strip through
 *           renderPanelStrip with the fixed panel arguments (0x14, 0x12, 0x118,
 *           0x13) and the main-RAM CLUT-bank byte clutBank as the fifth
 *           argument. When the saved-state byte D_8014865C is not the -1
 *           sentinel it formats ten times the main-RAM byte chargeAmountState into the
 *           shared text buffer D_80145AD4 through sprintf with this EMI's "%d"
 *           format string chargeAmountFormatStrings, submits that buffer through
 *           func_8016620C with the constants 0 and 8, submits the texture row
 *           0x1C at row 0x16 through drawEncodedTextAt with the constant 0xFF as
 *           the fourth argument and the value returned by resolveTextHandle(0xA1)
 *           as the fifth, and draws the money panel through
 *           drawShopMoneyPanel at (0x62, 0x28) with the constant 0 and the
 *           main-RAM value partyMoney. Finally, when bit 1 of the global gate
 *           halfword D_801490A4 is set, it re-arms the frame timer phaseTimer
 *           with 6, advances the UI sub-step byte D_80148652 by one and plays
 *           the cue 0x102 through the main-exe cue dispatcher queueFrontendCue.
 * @status exact
 * @match 100.00
 * @residual none
 */
void emitStripAmountSubstep(void) {
  /* Plain view of the volatile frame-timer cell: the guarded schedule keeps
   * the re-arm constant in the branch delay slot and hoists the sub-step load
   * above the store, which the volatile view's ordering barriers defeat (the
   * same shape as the sibling initShopUiSubstep). */
  u8* timer = (u8*)&phaseTimer;

  renderPanelStrip(0x14, 0x12, 0x118, 0x13, clutBank);
  if (D_8014865C != -1) {
    /* The amount is the shared header cell scaled by ten; the sibling sub-step
     * handler func_801D3D84 charges the same product against partyMoney.
     * The resolveTextHandle result is passed in place as the fifth argument of
     * drawEncodedTextAt, the shape the exact sibling
     * retreatShopPanelRowThenAdvanceUiSubstep uses for the same group. */
    sprintf((char*)D_80145AD4, chargeAmountFormatStrings, chargeAmountState * 10);
    func_8016620C(0, 8, (u32)D_80145AD4);
    drawEncodedTextAt(0x1C, 0x16, 0, 0xFF, resolveTextHandle(0xA1));
    drawShopMoneyPanel(0x62, 0x28, 0, partyMoney);
  }
  if (D_801490A4 & 2) {
    *timer = 6;
    D_80148652 += 1;
    queueFrontendCue(0x102);
  }
}
