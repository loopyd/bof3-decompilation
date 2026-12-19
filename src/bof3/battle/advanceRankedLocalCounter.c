#include "bof3/battle/battle03_internal.h"

/* @source 0x801DDFEC
 * @behavior scans the ranked owner list from the rankingCursor cursor up to the
 * volatile rankingCount count for the local battler named by the low byte of
 * arg0 and, when that battler's partyWorkRecordTable record sits in state 5 with a clear
 * packed high byte, advances its counter through advanceCounterStorePacked.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceRankedLocalCounter(u32 arg0) {
  u32 index;
  u32 battler;
  u8  key;

  if ((arg0 & 0xffu) >= 3u) {
    return;
  }
  index = rankingCursor - 1u;
  while ((index & 0xffu) < rankingCount) {
    /* The QI key is refreshed at the top of the loop body: the original keeps
     * the raw argument in $a0 and recomputes the low-byte mask for each of the
     * guard and the loop compare, and reorg steals this one into the latch
     * delay slot. Folding it with the guard's expression instead leaves the
     * masked value in $a0 across the loop and drops that delay slot. */
    key = arg0;
    battler = (&rankedOwnerListTable)[index & 0xffu];
    if (battler == key) {
      if (partyWorkRecordTable[battler].unk_119 != 5u) {
        return;
      }
      if ((partyWorkRecordTable[battler].unk_11a >> 8) != 0u) {
        return;
      }
      advanceCounterStorePacked(partyWorkRecordTable[battler].unk_122,
                                partyWorkRecordTable[battler].unk_11a);
      return;
    }
    index += 1u;
  }
}
