#include "bof3/ui/shop00_internal.h"

/* @source 0x801DE1C4
 * @behavior phase-table dispatcher: tail-calls slotListSetupTable[D_80148652],
 *           indexing the phase handler table with the current UI phase byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchUiSubTable2(void) {
  slotListSetupTable[D_80148652]();
}
