#include "bof3/battle/battle15_internal.h"

/* @source 0x8009EFB8
 * @behavior Selects the indexed battle-kind mask, invokes the selection helper,
 * and stores its signed result in the current selection record.
 * @status exact
 * @match 100.00
 * @residual none
 */
void applyKindMaskSelection(void) {
  u16 index;
  u8 arg0;
  u16 mask;
  u8 arg1;
  s16 result;

  index = battleStateCode;
  arg0 = actingBattlerWorkIndex;
  mask = selectionKindMaskTable[index].mask & 0x1FFu;
  arg1 = damageTargetIndexState;
  result = resolveBattlerDamageAmount(arg0, arg1, mask);
  selectionRecordPointerState.record[2] = result;
}
