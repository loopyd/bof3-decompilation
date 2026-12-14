#include "bof3/battle/battle03_internal.h"

/* @behavior dispatches the current local byte-3 presentation state through its
 * table.
 * @source 0x801E4490
 * @status exact
 * @match 100.00
 * @residual none
 */
void NO_SIBLING_CALLS dispatchMotionTable(void) {
  volatile u8* scratch;

  scratch = BATTLE_SCRATCH_CELL_U8PTR;
  motionSubstateHandlers[scratch[3]]();
}
