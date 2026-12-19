#include "bof3/ui/shop00_internal.h"

/* @source 0x801DE850
 * @behavior phase-table dispatcher: tail-calls dimTileSubstepTable[D_80148652],
 *           indexing the phase handler table with the current UI phase byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchUiSubTable3(void) {
  dimTileSubstepTable[D_80148652]();
}
