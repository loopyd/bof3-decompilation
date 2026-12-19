#include "bof3/battle/battle15_internal.h"

/**
 * @source 0x8009DCC8
 * @behavior Applies the indexed battle modifier and stores it in work field 4.
 * @status partial
 * @match 68.18
 * @residual prologue/global-load scheduling and index register differ
 */
void storeIndexedDamageResult(void)
{
  u16 index;
  u8 battler_index;
  u8 base_value;
  s16 result;

  index = battleStateCode;
  battler_index = actingBattlerWorkIndex;
  base_value = damageTargetIndexState;
  result = mathScaledDamageRoll(battler_index, base_value,
                         selectionActionPercentTable[index * 0x14], 0);
  selectionRecordPointerState.record[2] = result;
}
