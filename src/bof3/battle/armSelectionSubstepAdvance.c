#include "bof3/battle/battle15_internal.h"

/* @behavior Stores 2 into byte selectionSubstepState, reads byte D_801462E4, stores 1
 * into byte battleEffectModeState, then stores the previously read value plus 1 modulo
 * 256 into D_801462E4.
 * @source 0x800A5300
 * @status exact
 * @match 100.00
 * @residual none
 */
void armSelectionSubstepAdvance(void) {
  u8* counter;
  u8  value;

  counter = &D_801462E4;
  selectionSubstepState = 2;
  value = *counter;
  battleEffectModeState = 1;
  *counter = value + 1;
}
