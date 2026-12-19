#include "bof3/ui/shop00_internal.h"

/* @source 0x801E2590
 * @behavior phase-table dispatcher: tail-calls shopSubstepDispatchTable[D_80148652],
 *           indexing the phase handler table with the sub-step byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchUiSubTable8(void) {
  shopSubstepDispatchTable[D_80148652]();
}
