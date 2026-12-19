#include "bof3/battle/battle03_internal.h"

/* @behavior advances one local state-0x800 countdown path, restores saved local
 * coordinates when it completes, and emits one followup event when any battler
 * finished.
 * @source 0x801D54F8
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 resolveLocalFlag800Countdown(void) {
  u8 index;
  u8 count;
  u8 last_index;

  count = 0u;
  last_index = 0u;
  index = 0u;
  do {
    if ((checkBattlerBlockedUnavailable(index) == 0u) &&
        ((partyWorkRecordTable[index].unk_80 & 0x0800u) != 0u) &&
        (partyWorkRecordTable[index].unk_137 == 5u)) {
      last_index = index;
      count += 1u;
      partyWorkRecordTable[index].unk_137 = 0u;
      partyWorkRecordTable[index].unk_88 = partyWorkRecordTable[index].unk_90;
      partyWorkRecordTable[index].unk_8a = partyWorkRecordTable[index].unk_92;
      partyWorkRecordTable[index].unk_8c = partyWorkRecordTable[index].unk_9e;
      stateClearStatusBits(index, 0x8ffu); /* @source 0x800A36F0 @kind data */
    }
    index += 1u;
  } while (index < 3u);

  if (count != 0u) {
    u32 event_id;

    initUiBundleFixed();
    event_id = 0x2cu;
    if (count == 1u) {
      copyBattlerNameText(last_index);
      event_id = 0x2bu;
    }
    event_id = resolveTextHandle(event_id);
    setupEventDispatchSlot(2u, 0u, 0u, 0x2du, event_id);
    return 1u;
  }

  return 0u;
}
