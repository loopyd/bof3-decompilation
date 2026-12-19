#include "bof3/ui/shop00_internal.h"

/* @source 0x801E2048
 * @behavior phase-table dispatcher: tail-calls shopInitSubstepTable[D_80148652],
 *           indexing the phase handler table with the UI sub-step byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchUiSubTable6(void) {
  shopInitSubstepTable[D_80148652]();
}
