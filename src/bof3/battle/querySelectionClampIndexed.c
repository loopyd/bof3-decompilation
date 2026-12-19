#include "bof3/battle/battle15_internal.h"

/* @source 0x800A40D0
 * @behavior Tests the current selection roll and returns 1 on rejection.
 *   Otherwise uses the signed byte at selectionActionPercentTable plus the current table index
 *   times 20 as the delta for clampBattleModifier at the low-byte index,
 *   calls func_800A9BD8 with the current battler byte, and returns 0.
 * @status partial
 * @match 81.08
 * @residual Table-index and scaled-offset registers are exchanged; an extra
 *   low-byte return mask remains.
 */
u8 querySelectionClampIndexed(u8 index)
{
  u8 result;

  result = querySelectionChance(actingBattlerWorkIndex, damageTargetIndexState);
  if (result == 0) {
    clampBattleModifier((s8)selectionActionPercentTable[battleStateCode * 20], index);
    func_800A9BD8(damageTargetIndexState);
    result = 0;
  } else {
    result = 1;
  }
  return result;
}
