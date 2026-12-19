#include "bof3/ui/shop00_internal.h"

/* @source 0x801D46A4
 * @behavior phase-table dispatcher: tail-calls valuePanelSubstepTable[D_80148652],
 *           indexing the phase handler table with the current UI phase byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchUiSubTable1(void) {
  valuePanelSubstepTable[D_80148652]();
}
