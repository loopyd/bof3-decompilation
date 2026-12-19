#include "bof3/battle/battle15_internal.h"

/**
 * @source 0x800A3A10
 * @behavior Computes the selection success threshold from battle globals and
 * compares it with a random percentage roll.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 querySelectionChance(s32 battler_index, s32 selection_kind)
{
  s32 upper;
  s32 lower;
  s32 upper_base;
  s16 modifier;

  (void)battler_index;
  upper_base = selectionUpperRateState;
  upper = (upper_base / 5) + 50;
  if (upper >= 101) {
    upper = 100;
  }

  lower = selectionLowerRateState;
  lower = 125 - (lower / 5);
  if (lower < 50) {
    lower = 50;
  }

  modifier = queryElementModifierSentinel(selection_kind & 0xFF,
                           selectionKindMaskTable[battleStateCode].mask & 0x1FF);
  if (modifier != -1) {
    return (rand() % 100) >= ((upper * lower * modifier) / 10000);
  }

  return 0;
}
