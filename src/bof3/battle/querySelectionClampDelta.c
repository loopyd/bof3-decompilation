#include "bof3/battle/battle15_internal.h"

/* @source 0x800A4160
 * @behavior Tests the current selection roll and returns 1 when it rejects the
 *   operation. Otherwise adds the signed low byte of delta to byte +0x14 of
 *   the selection record at the low-byte index, clamps it through
 *   clampBattleModifier, calls func_800A9BD8 with the current battler
 *   byte damageTargetIndexState, and returns 0.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 querySelectionClampDelta(u8 index, s8 delta)
{
  if ((u8)querySelectionChance(actingBattlerWorkIndex, damageTargetIndexState) == 0) {
    clampBattleModifier(delta, index);
    func_800A9BD8(damageTargetIndexState);
    return 0;
  }
  return 1;
}
