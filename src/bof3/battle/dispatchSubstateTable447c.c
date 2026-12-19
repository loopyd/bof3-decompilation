#include "bof3/battle/battle15_internal.h"

/*
 * @source 0x80099328
 * @behavior Dispatches the selection-phase handler indexed by D_801462E4.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchSubstateTable447c(void) {
  selectionStepSubstateTable[D_801462E4]();
}
