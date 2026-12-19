#include "bof3/ui/shop00_internal.h"

/* @source 0x801D3AA8
 * @behavior phase-table dispatcher: tail-calls panelStripPhaseTable[D_80148652],
 *           indexing the phase handler table with the current UI phase byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callUiSubTable(void) {
  panelStripPhaseTable[D_80148652]();
}
