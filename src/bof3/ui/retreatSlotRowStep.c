#include "bof3/ui/shop00_internal.h"

/* @source 0x801D7D48
 * @behavior shop panel phase step sharing the entry sequence of the sibling
 *           steps commitSlotRowFlag and rollbackSlotRowStep: calls
 *           renderShopPriceList with the work-block index byte
 *           shopWorkBlockState[0], 0x98, 0x3F, 0 and 0xFF, then buildSlotList with 0,
 *           then forwards the same work-block index
 *           byte (read signed) to the shop panel helper
 *           emitLineRectangleBorder as the even value
 *           (index * 54 + 0x3E) & 0xFFFE alongside 0x11, 0x80, 0x34, 1 and 6;
 *           finally tests the byte counter
 *           tickPhaseTimerAdvance(&shopWorkBlockState[5],
 *           shopTransitionCodeState) and, when that counter returns a nonzero low byte, rolls
 *           the UI phase byte D_80148651 back by six.
 * @status exact
 * @match 100.00
 * @residual none
 */
void retreatSlotRowStep(void) {
  u8* work;

  work = shopWorkBlockState;
  renderShopPriceList(work[0], 0x98, 0x3F, 0, 0xFF);
  buildSlotList(0);
  emitLineRectangleBorder(0x11, ((s8)work[0] * 54 + 0x3E) & 0xFFFE, 0x80,
                              0x34, 1, 6);
  if ((u8)tickPhaseTimerAdvance(work + 5, shopTransitionCodeState)) {
    D_80148651 -= 6;
  }
}
