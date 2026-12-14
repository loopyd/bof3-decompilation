#include "bof3/battle/battle15_internal.h"

/* @source 0x800A4900
 * @behavior dispatches the byte-selected battle handler.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchMenuEntry(void) {
  battleSelectionHandlerTable43[D_801462E4]();
}
