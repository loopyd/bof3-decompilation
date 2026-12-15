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
  base_value = D_80146394;
  result = mathScaledDamageRoll(battler_index, base_value,
                         D_801CA71B[index * 0x14], 0);
  D_8014639C.record[2] = result;
}
