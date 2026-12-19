#include "bof3/battle/battle15_internal.h"

/* @source 0x80098B08
 * @behavior dispatches a byte-selected battle handler.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchSubstateTable4458(void) {
  eventDispatchSubstateTable[D_801462E4]();
}
