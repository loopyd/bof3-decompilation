#include "bof3/battle/battle15_internal.h"

/* @source 0x8009F320
 * @behavior Runs selection pass stateRefreshFlagStatus, then sets flag 0x200 in the
 * word indexed by damageTargetIndexState: the 0x140-stride local array at battlerFlagRecords
 * when actingBattlerWorkIndex is below three, otherwise the 0x118-stride reserve array
 * at enemyStatusFlagsTable using index minus three.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setSelectedBattlerFlag(void) {
  stateRefreshFlagStatus();
  if (*(u8 *)&actingBattlerWorkIndex < 3) {
    u32 local_index;

    local_index = *(u8 *)&damageTargetIndexState;
    battlerFlagRecords[local_index].flags_00 |= 0x200;
  } else {
    u32 reserve_index;

    reserve_index = *(u8 *)&damageTargetIndexState - 3;
    enemyStatusFlagsTable[reserve_index].word_00 |= 0x200;
  }
}
