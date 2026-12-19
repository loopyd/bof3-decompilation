#include "bof3/ui/shop00_internal.h"

/* @source 0x801D5AD0
 * @behavior shop sub-step handler at table entry 0x0F of the sub-step handler
 *           table valuePanelSubstepTable (dispatched through dispatchUiSubTable1 with the UI
 *           sub-step byte D_80148652 as index): emits the shop panel strip
 *           through this EMI's panel strip emitter renderPanelStrip with the fixed
 *           panel arguments (0x14, 0x12, 0x118, 0x13) and the main-RAM
 *           CLUT-bank byte clutBank as the fifth argument, submits the
 *           texture row 0x1C at row 0x16 through drawEncodedTextAt with the value
 *           returned by resolveTextHandle(0x91) as its fifth argument, then draws
 *           the sliding shop value panel through drawShopValuePanel at the origin
 *           (0x62, 0x4C) with the overlay flag byte valuePanelVariantState, the main-RAM
 *           byte D_8018E260 and the variant constant 1.
 *           When the two-option prompt helper renderOptionPromptChoice reports a choice
 *           through a nonzero low byte, the step either accepts the armed
 *           selection or cancels: while the work-block byte chargeArmedState is
 *           nonzero it plays the accept cue 0x104 through the cue dispatcher
 *           queueFrontendCue, clears that work-block byte and advances the UI
 *           sub-step byte D_80148652 by one; while that byte is zero it plays
 *           the cancel cue 0x106 and arms the sub-step byte with 4 instead.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderValueAcceptCancel(void) {
  s8* armed;

  renderPanelStrip(0x14, 0x12, 0x118, 0x13, clutBank);
  drawEncodedTextAt(0x1C, 0x16, 0, 0xFF, resolveTextHandle(0x91));
  drawShopValuePanel(0x62, 0x4C, valuePanelVariantState, D_8018E260, 1);
  if ((u8)renderOptionPromptChoice()) {
    /* The original materializes this cell's address once and reuses that base
     * for the signed load and the clear store (lui+addiu / lb 0() / sb 0()
     * through one callee-saved register), so both accesses go through the
     * pointer. */
    armed = (s8*)&chargeArmedState;
    if (*armed) {
      queueFrontendCue(0x104);
      *armed = 0;
      D_80148652 = D_80148652 + 1;
    } else {
      queueFrontendCue(0x106);
      D_80148652 = 4;
    }
  }
}
