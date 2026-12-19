#include "bof3/battle/battle03_internal.h"

/* @behavior walks active local and enemy battlers, reserving one queued slot for
 * each and copying its current state record into that slot.
 * @source 0x801DDB7C
 * @status exact
 * @match 100.00
 * @residual none
 */
void queueActiveBattlerSnapshots(void) {
  u8 index;

  index = 0u;
  while (index < 3u) {
    if ((partyWorkRecordTable[index].flags_00 & 1u) != 0u) {
      Battle03LocalWork* battle_work = &partyWorkRecordTable[index];

      BATTLE_LOCAL_SCRATCH_PTR = battle_work;
      BATTLE_LOCAL_WORK_PTR = battle_work;
      copyCurrentBattlerQueued();
    } else {
      claimFreeActionSlot(0u, 0u);
    }
    index += 1u;
  }

  index = 3u;
  while (index < 0x0bu) {
    if ((enemyReserveRecordsTable[index - 3u].unk_00 & 1u) != 0u) {
      Battle03EnemyWork* battle_work = &enemyReserveRecordsTable[index - 3u];

      BATTLE_ENEMY_SCRATCH_PTR = battle_work;
      BATTLE_CURRENT_ENEMY_PTR = battle_work;
      copyCurrentBattlerQueued();
    } else {
      claimFreeActionSlot(0u, 0u);
    }
    index += 1u;
  }
}
