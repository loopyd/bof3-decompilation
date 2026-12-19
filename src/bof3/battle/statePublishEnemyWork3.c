#include "bof3/battle/battle03_internal.h"

/* @source 0x801E257C
 * @behavior publishes the 0x118-byte work record at battlerWorkRecordsTable[index] as the
 * current enemy work, runs the enemy script byte helper stateDeriveScriptFlag for the
 * masked argument, then restores the previously published record.
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePublishEnemyWork(u8 index, u8 arg1) {
  Battle03EnemyWork* previous;

  previous = battleCurrentEnemyWork;
  /* battlerWorkRecordsTable holds 0x118-byte records, so index * 0x118 == this shift chain. */
  battleCurrentEnemyWork =
      (Battle03EnemyWork*)(battlerWorkRecordsTable + ((index * 36u - index) * 8u));
  stateDeriveScriptFlag(arg1);
  battleCurrentEnemyWork = previous;
}
