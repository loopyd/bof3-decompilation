#include "bof3/battle/battle15_internal.h"

/* @behavior sums elemental resistance modifiers for a battler based on a bitmask
 * of active elements. each element slot in the battler's data holds an index
 * into a s16 modifier table at 0x800b493c.
 * @source 0x800A2AE0
 * @status exact
 * @match 100.00
 * @residual none
 */
s16 mathSumElementResistance(u8 battler_index, u16 element_mask) {
  s32 result;
  u32 offset;
  u32 offset1;

  result = 0;

  if (battler_index < 3u) {
    if (element_mask & 1u) {
      result += battleElementResistanceModifier[resistanceLowTable[battler_index * 0x140u]];
    }
    if (element_mask & 2u) {
      result += battleElementResistanceModifier[resistanceLowMidTable[battler_index * 0x140u]];
    }
    if (element_mask & 4u) {
      result += battleElementResistanceModifier[resistanceMidTable[battler_index * 0x140u]];
    }
    if (element_mask & 8u) {
      result += battleElementResistanceModifier[resistanceHighMidTable[battler_index * 0x140u]];
    }
    if (element_mask & 0x10u) {
      result += battleElementResistanceModifier[resistanceHighTable[battler_index * 0x140u]];
    }
  } else {
    if (element_mask & 1u) {
      offset1 = (battler_index - 3) * 0x118;
      result += battleElementResistanceModifier[enemyElementFireTable[offset1]];
    }
    if (element_mask & 2u) {
      offset = (battler_index - 3) * 0x118;
      result += battleElementResistanceModifier[enemyElementIceTable[offset]];
    }
    if (element_mask & 4u) {
      offset = (battler_index - 3) * 0x118;
      result += battleElementResistanceModifier[enemyElementThunderTable[offset]];
    }
    if (element_mask & 8u) {
      offset = (battler_index - 3) * 0x118;
      result += battleElementResistanceModifier[enemyResistLowTable[offset]];
    }
    if (element_mask & 0x10u) {
      offset = (battler_index - 3) * 0x118;
      result += battleElementResistanceModifier[enemyResistHighTable[offset]];
    }
  }

  return result;
}
