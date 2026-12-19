#include "bof3/battle/battle03_internal.h"

/* @behavior computes average/max thresholds for eligible enemy and local battlers,
 * then marks the battlers that pass each threshold pair with the shared
 * `0x8000` state bit.
 * @source 0x801DB058
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 markBattlersMeetingOpposing(void) {
  u8  result;
  u16 total;
  u16 maximum;
  u8  count;
  u8  index;

  result = 0u;
  total = 0u;
  maximum = 0u;
  count = 0u;
  index = 3u;
  while (index < 0x0bu) {
    if (isBattlerRankingEligible(index) != 0u) {
      u16 value;

      value = enemyThresholdValues[index - 3u].half_00;
      total += value;
      if (maximum < value) {
        maximum = value;
      }
      count += 1u;
    }
    index += 1u;
  }

  if (total != 0u) {
    total = total / count;
  }

  count = 0u;
  index = 0u;
  while (index < 3u) {
    if ((isBattlerActorEligible(index) != 0u) &&
        (localBattlerMeetsThresholds(index, total, maximum) != 0u)) {
      battlerFlagRecords[index].flags_00 |= 0x8000u;
      count += 1u;
    }
    index += 1u;
  }

  if (count != 0u) {
    result += 1u;
  }

  total = 0u;
  maximum = 0u;
  count = 0u;
  index = 0u;
  while (index < 3u) {
    if (isBattlerRankingEligible(index) != 0u) {
      u16 value;

      value = partyRankingValueTable[index].half_00;
      total += value;
      if (maximum < value) {
        maximum = value;
      }
      count += 1u;
    }
    index += 1u;
  }

  if (total != 0u) {
    total = total / count;
  }

  index = 3u;
  while (index < 0x0bu) {
    if ((isBattlerActorEligible(index) != 0u) &&
        (enemyBattlerMeetsThresholds(index, total, maximum) != 0u)) {
      enemyStatusFlagsTable[index - 3u].word_00 |= 0x8000u;
    }
    index += 1u;
  }

  return result;
}
