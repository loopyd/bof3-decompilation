#include "bof3/battle/battle03_internal.h"

/* @behavior clears the small local/enemy action scratch flags for one battler and
 * removes it from the ranked owner list if present.
 * @source 0x801DD14C
 * @status exact
 * @match 100.00
 * @residual none
 */
void clearBattlerActionFlags(u8 arg0) {
  u8 arg_copy;
  u8 index;

  arg_copy = arg0;
  if (arg_copy < 3u) {
    partyWorkRecordTable[arg_copy].unk_119 = 0u;
    partyWorkRecordTable[arg_copy].unk_124 &= 0xfffffffdu;
    partyWorkRecordTable[arg_copy].unk_128 &= 0xfffffffbu;
  } else {
    enemyReserveRecordsTable[arg_copy - 3u].unk_f5 = 0u;
    enemyReserveRecordsTable[arg_copy - 3u].unk_100 &= 0xfffffffdu;
  }

  index = 0u;
  while (index < *(&rankingCount)) {
    if (arg0 == (&rankedOwnerListTable)[index]) {
      (&rankedOwnerListTable)[index] = 0xffu;
    }
    index += 1u;
  }
}
