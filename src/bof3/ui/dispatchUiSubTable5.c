#include "bof3/ui/shop00_internal.h"

/* @source 0x801E092C
 * @behavior phase-table dispatcher: tail-calls shopPhaseDispatchTable[D_80148652],
 *           indexing the phase handler table with the current UI phase byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchUiSubTable5(void) {
  shopPhaseDispatchTable[D_80148652]();
}
