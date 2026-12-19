#include "bof3/battle/battle15_internal.h"

/**
 * @source 0x800A5D00
 * @behavior Returns whether the selected battler's 0x140-stride halfword above
 * 0x80145F18 is at least the sum of the mapped lookup bytes of the four-byte
 * battle-grid cell selected by the two work counters above 0x80145518, where a
 * cell byte of 0xFF gates the whole test and each of the two trailing cell bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 queryCellCostAffordable2(void) {
  u8 sum;
  u16 value;
  u8 battler_index;

  if (gridCellStagingTable[gridTargetRowState + gridTargetColumnState][3] == 0xFF) {
    return 0;
  }

  sum = entryCostTable[gridCellStagingTable[gridTargetRowState + gridTargetColumnState][0]];
  if (gridCellStagingTable[gridTargetRowState + gridTargetColumnState][1] != 0xFF) {
    sum += entryCostTable[gridCellStagingTable[gridTargetRowState + gridTargetColumnState][1]];
  }
  if (gridCellStagingTable[gridTargetRowState + gridTargetColumnState][2] != 0xFF) {
    sum += entryCostTable[gridCellStagingTable[gridTargetRowState + gridTargetColumnState][2]];
  }

  battler_index = battleMessageSlotState[5];
  value = *(u16*)(partyCurrentHpTable + battler_index * 0x140 + 2);
  return value >= (u32)sum;
}
