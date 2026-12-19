#include "bof3/ui/shop00_internal.h"

/* @source 0x801D6184
 * @behavior phase-table dispatcher: tail-calls flagRebuildPhaseTable[D_80148651],
 *           indexing the phase handler table with the current UI phase byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchUiPhaseTable2(void) {
  flagRebuildPhaseTable[D_80148651]();
}
