#include "bof3/battle/battle03_internal.h"

/* @behavior dispatches the current queued-result substate byte through its table.
 * @source 0x801E4928
 * @status exact
 * @match 100.00
 * @residual none
 */
void NO_SIBLING_CALLS dispatchResultSubstateTable(void) {
  volatile u8* scratch;

  scratch = BATTLE_SCRATCH_CELL_U8PTR;
  resultSubstateHandlers[scratch[3]]();
}
