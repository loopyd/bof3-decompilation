#include "bof3/battle/battle15_internal.h"

extern u8 partyMarkCounter[]; /* @source 0x80145FC6 @kind unknown */

/**
 * @source 0x800A22CC
 * @behavior Runs selection pass stateRefreshFlagStatus, sets selected flag 0x4000
 *   at 0x80145FB8 (stride 0x140) for indices below three or 0x801EB734
 *   (stride 0x118) at index minus three otherwise, then reloads the selection
 *   and clears the corresponding byte at word +0x0E. Calls func_800A9BD8
 *   with damageTargetIndexState. Marking resets the counter.
 * @status exact
 * @match 100.00
 * @residual none
 */
void markSelectedRecord(void)
{
  u32 index;
  volatile u8 *selected;

  stateRefreshFlagStatus();
  selected = &actingBattlerWorkIndex;
  index = *(u8 *)selected;
  if (index < 3) {
    battlerFlagRecords[index].flags_00 |= 0x4000;
    index = *selected;
    partyMarkCounter[index * 0x140] = 0;
  } else {
    enemyStatusFlagsTable[index - 3].word_00 |= 0x4000;
    enemyStatusFlagsTable[*selected - 3].pad_04[10] = 0;
  }
  func_800A9BD8(damageTargetIndexState);
}
