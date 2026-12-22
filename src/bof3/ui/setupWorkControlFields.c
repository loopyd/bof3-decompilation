#include "bof3/ui/game00_internal.h"

/**
 * @source 0x8019BFD4
 * @behavior Copies two shared values into working state, initializes control
 * fields, and negates the signed value at viewDeltaState.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setupWorkControlFields(void) {
  u32 value_0;
  u32 value_1;
  s32 signed_value;

  value_0 = sharedPositionXState;
  value_1 = sharedPositionYState;
  signed_value = viewDeltaState;
  viewScaleState = 0x40;
  viewGateState = 1;
  renderPairXState = value_0;
  D_8014930C = value_1;
  viewDeltaState = -signed_value;
}
