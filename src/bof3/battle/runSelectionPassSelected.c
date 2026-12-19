#include "bof3/battle/battle15_internal.h"

/**
 * @source 0x800A1414
 * @behavior Runs selection pass stateRefreshFlagStatus, then sets flag 0x8000 in
 *   the record selected by actingBattlerWorkIndex: local record for indices below three,
 *   reserve record at index minus three otherwise.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runSelectionPassSelected(void)
{
  u32 index;

  stateRefreshFlagStatus();
  index = *(u8 *)&actingBattlerWorkIndex;
  if (index < 3) {
    battleActiveRecordState[index].flags |= 0x8000;
  } else {
    enemyReserveStatusState[index - 3].flags |= 0x8000;
  }
}
