#include "bof3/battle/battle03_internal.h"

/* @behavior clears paired local/enemy flag bits and associated countdown bytes for
 * the current battler, except under two specific global mode/kind combinations.
 * @source 0x801D4850
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePendingPairsExcept(void) {
  if ((battleActionModeState != 4u) ||
      (battleKindState != 0x27u)) {
    if (actingBattlerIndexState < 3u) {
      if ((partyWorkRecordTable[actingBattlerIndexState].unk_128 & 0x40u) != 0u) {
        partyWorkRecordTable[actingBattlerIndexState].unk_138 = 0u;
        partyWorkRecordTable[actingBattlerIndexState].unk_128 &= 0xffffffbfu;
      }
    } else {
      if ((enemyReserveRecordsTable[actingBattlerIndexState - 3u].unk_104 & 0x40u) !=
          0u) {
        enemyReserveRecordsTable[actingBattlerIndexState - 3u].unk_114 = 0u;
        enemyReserveRecordsTable[actingBattlerIndexState - 3u].unk_104 &= 0xffffffbfu;
      }
    }
  }

  if ((battleActionModeState != 4u) ||
      (battleKindState != 0xa3u)) {
    if (actingBattlerIndexState < 3u) {
      if ((partyWorkRecordTable[actingBattlerIndexState].unk_128 & 0x80u) != 0u) {
        partyWorkRecordTable[actingBattlerIndexState].unk_139 = 0u;
        partyWorkRecordTable[actingBattlerIndexState].unk_128 &= 0xffffff7fu;
      }
    } else {
      if ((enemyReserveRecordsTable[actingBattlerIndexState - 3u].unk_104 & 0x80u) !=
          0u) {
        enemyReserveRecordsTable[actingBattlerIndexState - 3u].unk_115 = 0u;
        enemyReserveRecordsTable[actingBattlerIndexState - 3u].unk_104 &= 0xffffff7fu;
      }
    }
  }
}
