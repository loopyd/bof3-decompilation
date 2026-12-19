#include "bof3/ui/shop00_internal.h"

/* @source 0x801D408C
 * @behavior phase step sibling of func_801D4CF0: draws the phase-relative
 *           three-row selector panel through renderRowSelectorPanel at
 *           x = phaseTimer * 48 + 0x6E with the y constant 0x4C, emits the shop
 *           panel strip through renderPanelStrip with the fixed panel arguments
 *           (0x14, 0x12, 0x118, 0x13) and the main-RAM CLUT-bank byte
 *           clutBank as the fifth argument, draws the money panel through
 *           drawShopMoneyPanel at (0x62, 0x28) with the constant 0 and the
 *           main-RAM value partyMoney when the saved-state byte D_8014865C is
 *           not -1, then advances the frame timer phaseTimer by one and, when
 *           the advanced byte reaches 6, either resets phaseTimer and advances
 *           the UI phase byte D_80148651 by three when the overlay byte
 *           selectorCancelState is set, or arms phaseTimer with 0x2D when the overlay
 *           byte selectorRowState is clear (otherwise 0), clears the UI sub-step byte
 *           D_80148652 and advances D_80148651 by selectorRowState + 1.
 * @status exact
 * @match 100.00
 * @residual none
 */
void selectorPanelPhaseStep(void) {
  u8* timer;
  u8 next;

  /* The original materializes the timer address once into a callee-saved
   * register and reuses that base for the coordinate load and the advance
   * load/store (lui+addiu / lbu / sb through one register); a direct volatile
   * symbol access folds and reloads instead (sibling shape: func_801D4CF0,
   * refreshListBackgroundStep, same byte). This function takes that base through an
   * explicitly non-volatile byte view: the original sinks the phaseTimer store
   * of the selectorRowState arm into the following jump's delay slot, which the
   * volatile view blocks with a nop (all access widths, order and values are
   * unchanged; the qualified declaration in the shared header belongs to the
   * other shop phase steps). */
  timer = (u8*)&phaseTimer;
  renderRowSelectorPanel((*timer * 48) + 0x6E, 0x4C);
  renderPanelStrip(0x14, 0x12, 0x118, 0x13, clutBank);
  if (D_8014865C != -1) {
    drawShopMoneyPanel(0x62, 0x28, 0, partyMoney);
  }
  next = *timer + 1;
  *timer = next;
  if (next == 6) {
    if (selectorCancelState != 0) {
      u8 phase;

      phase = D_80148651;
      *timer = 0;
      D_80148651 = phase + 3;
    } else {
      /* The arm order is load-bearing: with the 0x2D store as the tested
       * fall-through arm the original branches to the zero store and keeps
       * the constant in the test's delay slot. */
      if (selectorRowState == 0) {
        *timer = 0x2D;
      } else {
        *timer = 0;
      }
      {
        u8* phaseByte;

        /* The original holds the phase-byte address in a register across the
         * sub-step store and the phase byte's read-modify-write instead of
         * re-materializing it per access. */
        phaseByte = &D_80148651;
        D_80148652 = 0;
        *phaseByte += selectorRowState + 1;
      }
    }
  }
}
