#include "bof3/battle/battle03_internal.h"

/* @behavior resets one local/enemy `0x80` path, zeroes saved values, rebuilds the
 * followup state bytes, and queues the common event when needed.
 * @source 0x801D5BC0
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 resetFlag80Countdown(void) {
  u8 index;
  u8 count;

  count = 0u;
  index = 0u;
  do {
    if (checkBattlerBlockedUnavailable(index) == 0u) {
      if ((partyWorkRecordTable[index].unk_80 & 0x80u) != 0u) {
        partyWorkRecordTable[index].unk_11e = 0u;
        partyWorkRecordTable[index].unk_11c = 0u;
        initDeferredBattlerCountdown(index);
        count += 1u;
        partyWorkRecordTable[index].unk_01 = 6u;
        partyWorkRecordTable[index].unk_02 = 5u;
        partyWorkRecordTable[index].unk_04 = 0u;
        partyWorkRecordTable[index].unk_03 = 0u;
        partyWorkRecordTable[index].unk_120 = 0x11u;
        markPendingBit(index);
      }
    }
    index += 1u;
  } while (index < 3u);

  index = 3u;
  do {
    u32 slot;

    if (checkBattlerBlockedUnavailable(index) == 0u) {
      slot = index - 3u;
      if ((enemyReserveRecordsTable[slot].unk_82 & 0x80u) != 0u) {
        enemyReserveRecordsTable[slot].unk_fa = 0u;
        enemyReserveRecordsTable[slot].unk_f8 = 0u;
        initDeferredBattlerCountdown(index);
        count += 1u;
        enemyReserveRecordsTable[slot].unk_01 = 6u;
        enemyReserveRecordsTable[slot].unk_02 = 5u;
        enemyReserveRecordsTable[slot].unk_04 = 0u;
        enemyReserveRecordsTable[slot].unk_03 = 0u;
        enemyReserveRecordsTable[slot].unk_fc = 0x11u;
        markPendingBit(index);
      }
    }
    index += 1u;
  } while (index < 0x0bu);

  if (count != 0u) {
    u32 event_id;

    initUiBundleFixed();
    event_id = resolveTextHandle(0x18u);
    setupEventDispatchSlot(2u, 0u, 0u, 0x2du, event_id);
    return 1u;
  }

  return 0u;
}
