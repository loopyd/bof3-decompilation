#include "bof3/battle/battle15_internal.h"

/**
 * @source 0x800A1AD0
 * @behavior Sets selection record byte +0x08 to 2, applies the indexed battle
 *   modifier with element flag 1, and stores its result in record field +0x06.
 * @status partial
 * @match 88.89
 * @residual Constant scheduling and an unfilled jal delay slot add one instruction.
 */
void stateStoreIndexedModifier(void)
{
  u32 index;
  u8 selection_index;
  u8 battler_index;
  s16 result;

  ((u8 *)selectionRecordPointerState.record)[8] = 2;
  index = battleStateCode;
  selection_index = actingBattlerWorkIndex;
  battler_index = damageTargetIndexState;
  result = mathScaledDamageRoll(selection_index, battler_index,
                        selectionActionPercentTable[index * 0x14], 1);
  selectionRecordPointerState.record[3] = result;
}
