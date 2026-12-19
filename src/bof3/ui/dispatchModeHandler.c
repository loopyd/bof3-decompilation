#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D25D8
 * @behavior dispatches the mode handler selected by modeIndex through the
 * modeDispatchTable function-pointer table.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchModeHandler(void) {
  modeDispatchTable[modeIndex]();
}
