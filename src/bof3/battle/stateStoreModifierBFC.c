#include "bof3/battle/battle15_internal.h"

/* @source 0x800A0BF4
 * @behavior Stores the value returned by mathNegatedScaleRoll for the bytes
 *   actingBattlerWorkIndex and D_80146394 into field +0x04 of the selection record
 *   pointer D_8014639C.record, then applies the 0xBFC flags value to the byte
 *   D_80146394 through stateClearStatusBits.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateStoreModifierBFC(void) {
  *(volatile s16 *)&D_8014639C.record[2] = mathNegatedScaleRoll(actingBattlerWorkIndex, D_80146394);
  stateClearStatusBits(D_80146394, 0xBFC);
}
