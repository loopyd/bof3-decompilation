#include "bof3/battle/battle15_internal.h"

/* @source 0x80096B24
 * @behavior Stores selection slot 3, resets selection state, and advances phase.
 * @status exact
 * @match 100.00
 * @residual none
 */
void storeSlot3AdvanceSubstate(void) {
  u8 value;

  *D_801EB4D8 = queryAvailableBattlerSlot(3);
  value = D_801462E4;
  battleSelectionGate = 1;
  D_80145AC8 = 0;
  D_801462E4 = value + 1;
}
