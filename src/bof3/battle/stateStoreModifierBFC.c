#include "bof3/battle/battle15_internal.h"

/* @source 0x800A0BF4
 * @behavior Stores the value returned by mathNegatedScaleRoll for the bytes
 *   actingBattlerWorkIndex and damageTargetIndexState into field +0x04 of the selection record
 *   pointer selectionRecordPointerState.record, then applies the 0xBFC flags value to the byte
 *   damageTargetIndexState through stateClearStatusBits.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateStoreModifierBFC(void) {
  *(volatile s16 *)&selectionRecordPointerState.record[2] = mathNegatedScaleRoll(actingBattlerWorkIndex, damageTargetIndexState);
  stateClearStatusBits(damageTargetIndexState, 0xBFC);
}
