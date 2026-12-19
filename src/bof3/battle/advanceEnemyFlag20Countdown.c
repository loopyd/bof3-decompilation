#include "bof3/battle/battle03_internal.h"

/* @behavior advances one enemy `0x20` countdown path, clearing the flag and queuing
 * a followup event once one or more battlers complete.
 * @source 0x801D5A60
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 advanceEnemyFlag20Countdown(void) {
  u8 index;
  u8 count;
  u8 last_index;

  count = 0u;
  last_index = 0u;
  index = 3u;
  do {
    u32 slot;

    if (checkBattlerBlockedUnavailable(index) == 0u) {
      slot = index - 3u;
      if ((enemyReserveRecordsTable[slot].unk_82 & 0x20u) != 0u) {
        if (shouldTriggerBattlerCountdown(index) != 0u) {
          u16 flags;

          last_index = index;
          flags = enemyReserveRecordsTable[slot].unk_82;
          enemyReserveRecordsTable[slot].unk_fd = 0u;
          enemyReserveRecordsTable[slot].unk_82 = flags & 0xffdfu;
          count += 1u;
        } else {
          enemyReserveRecordsTable[slot].unk_fd += 1u;
        }
      }
    }
    index += 1u;
  } while (index < 0x0bu);

  if (count != 0u) {
    u32 event_id;

    initUiBundleFixed();
    event_id = 0x2au;
    if (count == 1u) {
      submitEnemyScriptBlock(last_index);
      event_id = 0x28u;
    }
    event_id = resolveTextHandle(event_id);
    setupEventDispatchSlot(2u, 0u, 0u, 0x2du, event_id);
    return 1u;
  }

  return 0u;
}
