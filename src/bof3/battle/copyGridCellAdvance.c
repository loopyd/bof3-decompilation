#include "bof3/battle/battle15_internal.h"

/**
 * @source 0x800A6488
 * @behavior Copies one four-byte battle-grid cell between coordinate-selected
 * buffers, then advances the battle state byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void copyGridCellAdvance(void) {
  s16 *dst_row = &gridTargetRowState;
  u8 *state = &D_801462E4;

  gridCellStagingTable[*dst_row + gridTargetColumnState][0] =
      activeGridCellTable[gridRowOffsetState + gridColumnOffsetState][0];
  gridCellStagingTable[*dst_row + gridTargetColumnState][1] =
      activeGridCellTable[gridRowOffsetState + gridColumnOffsetState][1];
  gridCellStagingTable[*dst_row + gridTargetColumnState][2] =
      activeGridCellTable[gridRowOffsetState + gridColumnOffsetState][2];
  gridCellStagingTable[*dst_row + gridTargetColumnState][3] =
      activeGridCellTable[gridRowOffsetState + gridColumnOffsetState][3];
  *state = *state + 1;
}
