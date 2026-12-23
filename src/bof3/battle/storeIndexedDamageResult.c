#include "bof3/battle/battle15_internal.h"

/**
 * @source 0x8009DCC8
 * @behavior Applies the indexed battle modifier and stores it in work field 4.
 * @status partial
 * @match 95.45
 * @residual Stack adjustment precedes the three input loads instead of following them.
 */
void storeIndexedDamageResult(void)
{
  u16 action_or_damage;
  u8 acting_index;
  u8 target_index;

  action_or_damage = battleStateCode;
  acting_index = actingBattlerWorkIndex;
  target_index = damageTargetIndexState;
  action_or_damage = mathScaledDamageRoll(
      acting_index, target_index, selectionActionPercentTable[action_or_damage * 0x14], 0);
  selectionRecordPointerState.record[2] = (s16)action_or_damage;
}
