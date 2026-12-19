#include "bof3/battle/battle15_internal.h"

/**
 * @source 0x8009EECC
 * @behavior Applies the battle modifier for the current battler index and base
 * value with element flag 0x14 and stores the signed halfword result in work
 * field 4 of the record pointed to by selectionRecordPointerState.record.
 * @status exact
 * @match 100.00
 * @residual none
 */
void storeFixedDamageResult(void)
{
  u8 battler_index;
  u8 base_value;
  s16 result;

  battler_index = actingBattlerWorkIndex;
  base_value = damageTargetIndexState;
  result = mathScaledDamageRoll(battler_index, base_value, 0x14, 0);
  selectionRecordPointerState.record[2] = result;
}
