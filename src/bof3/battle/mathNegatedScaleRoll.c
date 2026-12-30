#include "bof3/battle/battle15_internal.h"

/**
 * @source 0x800A30E8
 * @behavior Computes a negated, table-scaled battle value for a selector: the
 *   battle globals selectionUpperRateState (+100) and battleStateCode (times 20) scale the
 *   percentage byte of the record at selectionActionPercentTable, and the selector byte picks
 *   the element byte of the 320-byte-stride table at 0x80145F34 (indices below
 *   three) or of the 280-byte-stride table at 0x801EB6E4 (larger indices),
 *   which selects the s16 modifier table at 0x800B497C; the signed result is
 *   divided by 10000, negated and returned as a sign-extended s16.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 mathNegatedScaleRoll(u32 unused, u8 selector)
{
  u32 amount = selectionUpperRateState;
  u32 record = battleStateCode;
  u32 base;
  u32 percent;
  u32 index;
  u32 offset;
  u32 element;

  (void)unused;
  amount = amount + 100;
  record = record * 20;
  amount = amount * 100;
  percent = selectionActionPercentTable[record];
  base = (percent * amount) / 100;
  index = selector;
  if (index < 3) {
    element = elementModifierSelectorTable[index * 320];
  } else {
    offset = (index - 3) * 280;
    element = enemyElementScaleTable[offset];
  }
  base = ((s32)base * negatedScaleTable[element]) / 10000;
  return (s16)-base;
}
