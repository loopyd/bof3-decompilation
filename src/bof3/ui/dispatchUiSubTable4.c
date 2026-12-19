#include "bof3/ui/shop00_internal.h"

/* @source 0x801DFDB8
 * @behavior phase-table dispatcher: tail-calls noteListSubstepTable[D_80148652],
 *           indexing the phase handler table with the current UI phase byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchUiSubTable4(void) {
  noteListSubstepTable[D_80148652]();
}
