#include "bof3/battle/battle15_internal.h"

/* @source 0x8009B964
 * @behavior dispatches the battle selection handler indexed by D_801462E4.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchSelectionGate(void) {
  battleSelectionHandlerTable442[D_801462E4]();
}
