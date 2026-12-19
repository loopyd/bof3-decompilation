#include "bof3/battle/battle15_internal.h"

/* @source 0x8009DE18
 * @behavior Stores the value returned by mathNegatedScaleRoll for the bytes
 *   actingBattlerWorkIndex and damageTargetIndexState into field +0x04 of the selection record
 *   pointer selectionRecordPointerState.record.
 * @status exact
 * @match 100.00
 * @residual none
 */
void storeNegatedScaledValue(void) {
  selectionRecordPointerState.record[2] = mathNegatedScaleRoll(actingBattlerWorkIndex, damageTargetIndexState);
}
