#include "bof3/ui/shop00_internal.h"

/* @source 0x801D7CC8
 * @behavior shop panel phase step sharing the entry sequence of the sibling
 *           steps commitSlotRowFlag and func_801D7D48: calls
 *           renderShopPriceList with the work-block index byte
 *           shopWorkBlockState[0], 0x98, 0x3F, 0 and 0xFF, then buildSlotList with 0,
 *           then tests the byte counter
 *           tickPhaseTimerAdvance(&shopWorkBlockState[5], 0x10); when
 *           that counter returns a
 *           nonzero low byte the step rolls the UI phase byte D_80148651 back
 *           by two and clears the frame timer phaseTimer, and when it returns
 *           zero neither cell is touched.
 * @status exact
 * @match 100.00
 * @residual none
 */
void rollbackSlotRowStep(void) {
  u8* work;

  work = shopWorkBlockState;
  renderShopPriceList(work[0], 0x98, 0x3F, 0, 0xFF);
  buildSlotList(0);
  if ((u8)tickPhaseTimerAdvance(work + 5, 0x10)) {
    phaseTimer = 0;
    D_80148651 -= 2;
  }
}
