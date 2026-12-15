#include "bof3/battle/battle15_internal.h"

/* @behavior resets the selection state, then applies input_mask when selection remains.
 * @source 0x800A41D8
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 resetSelectionApplyInput(s32 input_mask) {
  stateRefreshFlagStatus();
  if ((u8)querySelectionChance(actingBattlerWorkIndex, D_80146394) == 0) {
    func_800A31E0(D_80146394, (u16)input_mask);
    return 0;
  }
  return 1;
}
