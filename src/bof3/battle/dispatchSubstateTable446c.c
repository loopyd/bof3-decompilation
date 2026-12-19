#include "bof3/battle/battle15_internal.h"

/* @source 0x80099178
 * @behavior dispatches a byte-selected battle handler.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchSubstateTable446c(void) {
  queueEventSubstateTable[D_801462E4]();
}
