#include "bof3/battle/battle15_internal.h"

/* @source 0x8009EA8C
 * @behavior Calls resolveBattlerDamageAmount with bytes actingBattlerWorkIndex and damageTargetIndexState and argument
 * 0xFFFF. Arithmetic-shifts its signed low halfword right by 1 and stores it
 * at byte +0x04 through the pointer loaded from selectionResultPointerState.
 * @status exact
 * @match 100.00
 * @residual none
 */
void storeHalvedSelectionResult(void) {
  selectionRecordPointerState.record[2] = resolveBattlerDamageAmount(actingBattlerWorkIndex, damageTargetIndexState, 0xFFFF) >> 1;
}
