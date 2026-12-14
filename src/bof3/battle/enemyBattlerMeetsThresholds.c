#include "bof3/battle/battle03_internal.h"

/* @behavior reports whether one enemy battler's `0xa8` value is large enough for
 * the current average/max threshold pair.
 * @source 0x801DB3E4
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 enemyBattlerMeetsThresholds(u32 arg0, s32 arg1, u32 arg2) {
  u32 value;

  arg1 &= 0xffff;
  do {
    arg0 = (arg0 & 0xffu) - 3u;
    value = arg0 << 3;
    value += arg0;
    value <<= 2;
    value -= arg0;
    value <<= 3;
    value = ((Battle03EnemyHalfRecord*)((u8*)enemyThresholdValues + value))->half_00;
  } while (0);
  return ((arg1 << 1) <= (s32)value) && ((arg2 & 0xffffu) <= value);
}
