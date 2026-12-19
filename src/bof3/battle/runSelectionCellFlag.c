#include "bof3/battle/battle15_internal.h"

/**
 * @source 0x800A1704
 * @behavior Runs selection pass stateRefreshFlagStatus, then sets flag 0x100 in
 *   the word at selected local record +0x128 for indices below three,
 *   or selected reserve record +0x104 at index minus three otherwise.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runSelectionCellFlag(void)
{
  u32 index;

  stateRefreshFlagStatus();
  index = *(u8 *)&actingBattlerWorkIndex;
  if (index < 3) {
    battlerFlagRecords[index].flags_00 |= 0x100;
  } else {
    enemyStatusFlagsTable[index - 3].word_00 |= 0x100;
  }
}
