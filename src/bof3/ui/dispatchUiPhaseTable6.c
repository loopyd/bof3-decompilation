#include "bof3/ui/shop00_internal.h"

/* @source 0x801E200C
 * @behavior phase-table dispatcher: tail-calls shopPhaseStepTable[D_80148651],
 *           indexing the phase handler table with the current UI phase byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchUiPhaseTable6(void) {
  shopPhaseStepTable[D_80148651]();
}
