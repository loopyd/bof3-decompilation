#include "bof3/battle/battle15_internal.h"

/* @behavior dispatches the current battle-selection substate through its handler table.
 * @source 0x80099F90
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchSubstateTable448c(void) {
  selectionInitSubstateTable[D_801462E4]();
}
