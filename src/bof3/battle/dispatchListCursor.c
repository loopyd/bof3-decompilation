#include "bof3/battle/battle15_internal.h"

/* @source 0x80096F00
 * @behavior dispatches the byte-selected battle handler.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchListCursor(void) {
  listCursorHandlerTable[D_801462E3]();
}
